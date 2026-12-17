// do@Redlive

#include "gfx_texture_manager.h"

#include "texture.h"
#include "runtime/function/graphics/draw_command_list.h"
#include "runtime/function/render/render_command.h"
#include "runtime/function/render/render_service/render_resource_service.h"
#include "runtime/function/render/shader/descriptor_table_manager.h"

namespace dodoe {

    GfxTextureHandle Texture::getGpuHandle() const {
        return m_gpu_manager ? m_gpu_manager->resolveTexture(getInstanceID()) : GfxTextureHandle{};
    }

    void GfxTextureManager::initialize(DescriptorTableManager* descriptor_table,
                                       RenderResourceService* resource_service, const Bool bindless) {
        m_descriptor_table = descriptor_table;
        m_resource_service = resource_service;
        m_bindless = bindless;
    }

    GfxTextureHandle GfxTextureManager::createTexture(const GfxTextureDesc& desc) {
        return m_resource_service ? m_resource_service->createTexture(desc) : GfxTextureHandle{};
    }

    Bool GfxTextureManager::submitStartupUploads(const DynamicArray<StartupUpload>& uploads) {
        if (!m_resource_service) return false;
        DynamicArray<TextureUploadData> commands;
        commands.reserve(uploads.size());
        for (const auto& upload : uploads) {
            commands.push_back({upload.texture, upload.mip_level, upload.array_slice, upload.data, upload.row_pitch});
        }
        return m_resource_service->submitStartupUploads(commands);
    }

    DescriptorIndex GfxTextureManager::createDescriptor(
        DrawCommandList& commands, const GfxTextureHandle& texture, const UInt32 slot) {
        return m_descriptor_table ? m_descriptor_table->createDescriptor(commands, texture, slot) : -1;
    }

    void GfxTextureManager::registerTexture(const InstanceID id, GfxTextureHandle texture, const UInt32 slot) {
        if (id != 0 && texture) m_textures.insert_or_assign(id, texture);
        if (slot != (std::numeric_limits<UInt32>::max)()) {
            if (m_slots.size() <= slot) m_slots.resize(static_cast<Size_t>(slot) + 1);
            m_slots[slot] = std::move(texture);
        }
    }

    GfxTextureHandle GfxTextureManager::resolveTexture(const InstanceID id) const {
        const auto it = m_textures.find(id);
        return it != m_textures.end() ? it->second : GfxTextureHandle{};
    }

    GfxTextureHandle GfxTextureManager::resolveSlot(const UInt32 slot) const {
        return slot < m_slots.size() ? m_slots[slot] : GfxTextureHandle{};
    }

    void GfxTextureManager::clear() {
        m_textures.clear();
        m_slots.clear();
        m_descriptor_table = nullptr;
        m_resource_service = nullptr;
        m_bindless = false;
    }

    Bool GfxTextureManager::stageTexture(ResourceCommand& cmd) {
        DO_PROFILE_SCOPE_CATEGORY("GfxTextureManager::stageTexture", "render-command");
        if (cmd.texture_id == 0 || !m_resource_service || cmd.texture_uploads.empty() ||
            (!cmd.texture_is_cubemap && cmd.texture_slot == (std::numeric_limits<UInt32>::max)())) {
            DO_WARN("GfxTextureManager::stageTexture: invalid texture resource command");
            return false;
        }
        if (m_bindless && !m_descriptor_table) {
            DO_ERROR("GfxTextureManager::stageTexture: bindless descriptor table is unavailable");
            return false;
        }
        auto handle = m_resource_service->createTexture(cmd.texture_desc);
        if (!handle) {
            DO_ERROR("GfxTextureManager::stageTexture: texture creation failed (id={})", cmd.texture_id);
            return false;
        }

        for (const TextureSubresourceUpload& upload : cmd.texture_uploads) {
            if (upload.data_offset > cmd.resource_data.size() ||
                upload.data_size > cmd.resource_data.size() - upload.data_offset ||
                upload.mip_level >= cmd.texture_desc.mipLevels ||
                upload.array_slice >= cmd.texture_desc.arraySize || upload.row_pitch == 0) {
                DO_ERROR("GfxTextureManager::stageTexture: invalid upload subresource (id={})", cmd.texture_id);
                return false;
            }
            if (!m_resource_service->enqueueTextureUpload(GetRenderResourceCommands(), {
                    handle, upload.mip_level, upload.array_slice,
                    cmd.resource_data.data() + upload.data_offset, upload.row_pitch})) {
                DO_ERROR("GfxTextureManager::stageTexture: upload enqueue failed (id={})", cmd.texture_id);
                return false;
            }
        }

        if (!cmd.texture_is_cubemap && m_bindless) {
            const DescriptorIndex desc_idx = m_descriptor_table->createDescriptor(
                GetRenderResourceCommands(), handle, cmd.texture_slot);
            if (desc_idx < 0 || static_cast<UInt32>(desc_idx) != cmd.texture_slot) {
                DO_ERROR("GfxTextureManager::stageTexture: descriptor slot mismatch (id={}, expected={})",
                    cmd.texture_id, cmd.texture_slot);
                return false;
            }
        }
        registerTexture(cmd.texture_id, handle,
            cmd.texture_is_cubemap ? (std::numeric_limits<UInt32>::max)() : cmd.texture_slot);
        return true;
    }

} // namespace dodoe
