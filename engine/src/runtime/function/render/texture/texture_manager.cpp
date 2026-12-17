// do@Redlive

#include "texture_manager.h"
#include "gfx_texture_manager.h"

#include "texture.h"
#include "mip_chain.h"
#include "ibl_math.h"

#include "runtime/core/utils/common.h"
#include "runtime/core/object/object_id.h"
#include "runtime/core/context/system_context.h"
#include "runtime/resource/asset/types/cubemap_asset.h"
#include "runtime/resource/asset/types/texture_asset.h"
#include "runtime/resource/parser/texture_blob.h"
#include "runtime/function/render/render_command.h"
#include "runtime/function/render/render_settings.h"

namespace dodoe {

    void TextureManager::AppendTextureUpload(ResourceCommand& cmd, const UInt32 mip_level,
                                             const UInt32 array_slice, const Size_t row_pitch,
                                             const void* data, const Size_t data_size) {
        const Size_t data_offset = cmd.resource_data.size();
        cmd.resource_data.resize(data_offset + data_size);
        if (data_size > 0) {
            std::memcpy(cmd.resource_data.data() + data_offset, data, data_size);
        }
        cmd.texture_uploads.push_back({mip_level, array_slice, row_pitch, data_offset, data_size});
    }

    Texture2D* TextureManager::createTexture2D(const ObjectID& id, const TextureAsset& asset) {
        const TextureBlob& data = asset.getBlob();
        if (!data.isValid()) {
            DO_ERROR("TextureManager::createTexture2D: texture asset '{}' has no pixel data", asset.getName());
            return nullptr;
        }
        auto* render_system = GetRenderSystem();
        if (!render_system) {
            DO_ERROR("TextureManager::createTexture2D: render system is unavailable");
            return nullptr;
        }

        const UInt32 width = static_cast<UInt32>(data.width);
        const UInt32 height = static_cast<UInt32>(data.height);
        const UInt32 bytes_per_pixel = data.is_hdr ? 16u : 4u;
        DynamicArray<DynamicArray<UByte>> generated_mips{};
        UInt32 mip_count = 1;
        mipgen::BuildMipChain(static_cast<const UByte*>(data.pixels), data.is_hdr, width, height,
                              generated_mips, mip_count);

        ResourceCommand cmd{};
        cmd.type = ResourceCommandType::CreateTexture;
        cmd.texture_desc = GfxTextureDesc()
            .setDimension(GfxTextureDimension::Texture2D)
            .setWidth(width)
            .setHeight(height)
            .setFormat(data.is_hdr ? GfxFormat::RGBA32_FLOAT : GfxFormat::RGBA8_UNORM)
            .setMipLevels(Math::Max(mip_count, 1u))
            .enableAutomaticStateTracking(GfxResourceStates::ShaderResource)
            .setDebugName(asset.getName());
        const Size_t base_size = static_cast<Size_t>(width) * height * bytes_per_pixel;
        AppendTextureUpload(cmd, 0, 0, static_cast<Size_t>(width) * bytes_per_pixel, data.pixels, base_size);
        UInt32 mip_width = width;
        UInt32 mip_height = height;
        for (UInt32 mip = 1; mip < mip_count && mip - 1 < generated_mips.size(); ++mip) {
            mip_width = Math::Max(mip_width / 2u, 1u);
            mip_height = Math::Max(mip_height / 2u, 1u);
            const auto& mip_bytes = generated_mips[mip - 1];
            AppendTextureUpload(cmd, mip, 0, static_cast<Size_t>(mip_width) * bytes_per_pixel,
                                mip_bytes.data(), mip_bytes.size());
        }

        auto texture = create_scope<Texture2D>(id);
        Texture2D* texture_raw = texture.get();
        texture_raw->setDimensions(data.width, data.height);
        texture_raw->setName(asset.getName());
        texture_raw->setGpuTextureManager(m_gpu_texture_manager);
        const UInt32 texture_slot = m_next_texture_slot++;
        texture_raw->setSlot(texture_slot);
        texture_raw->setDescriptorIndex(static_cast<DescriptorIndex>(texture_slot));
        cmd.texture_id = texture_raw->getInstanceID();
        cmd.texture_slot = texture_slot;
        m_texture2d_cache.emplace(texture_raw->getInstanceID(), std::move(texture));
        render_system->getCommandRecorder().recordResourceCommand(std::move(cmd));
        return texture_raw;
    }

    TextureCubemap* TextureManager::createTextureCubemap(const ObjectID& id, const CubemapAsset& asset) {
        auto* render_system = GetRenderSystem();
        if (!render_system) {
            DO_ERROR("TextureManager::createTextureCubemap: render system is unavailable");
            return nullptr;
        }
        ResourceCommand cmd{};
        Int32 face_size = 0;
        Vector4f irradiance_sh[9]{};
        if (!prepareCubemapTexture(asset, cmd, face_size, irradiance_sh)) {
            return nullptr;
        }

        auto texture = create_scope<TextureCubemap>(id);
        TextureCubemap* texture_raw = texture.get();
        texture_raw->setName(asset.getName());
        texture_raw->setFacePaths(asset.getFacePaths());
        texture_raw->setFaceSize(face_size);
        texture_raw->setIrradianceSH(irradiance_sh);
        texture_raw->setGpuTextureManager(m_gpu_texture_manager);
        const InstanceID instance_id = texture_raw->getInstanceID();
        cmd.texture_id = instance_id;
        cmd.texture_is_cubemap = true;
        m_cubemap_cache.emplace(instance_id, std::move(texture));
        render_system->getCommandRecorder().recordResourceCommand(std::move(cmd));
        return texture_raw;
    }

    Bool TextureManager::initialize(const TextureManagerCreateInfo& info) {
        DO_PROFILE_SCOPE_CATEGORY("TextureManager::initialize", "startup");
        m_gpu_texture_manager = info.gfx_texture_manager;
        if (!m_gpu_texture_manager) {
            DO_ERROR("TextureManager::initialize: GfxTextureManager is unavailable");
            return false;
        }
        if (!createFallbackTexture() || !createBrdfLookupTexture()) {
            shutdown();
            return false;
        }
        DO_INFO("TextureManager: initialized (bindless={})", RenderSettings::IsBindlessActive());
        return true;
    }

    void TextureManager::shutdown() {
        DO_PROFILE_SCOPE_CATEGORY("TextureManager::shutdown", "shutdown");
        DO_INFO("TextureManager: releasing {} 2D texture(s) and {} cubemap(s)",
            m_texture2d_cache.size(), m_cubemap_cache.size());
        m_texture2d_cache.clear();
        m_cubemap_cache.clear();
        m_next_texture_slot = 0;
        m_fallback_texture2d = {};
        m_fallback_cubemap = {};
        m_brdf_lut = {};
        m_gpu_texture_manager = nullptr;
    }

    Texture2D* TextureManager::getFallbackTexture2D() const {
        return m_fallback_texture2d.get();
    }

    TextureCubemap* TextureManager::getFallbackCubemap() const {
        return m_fallback_cubemap.get();
    }

    Texture2D* TextureManager::getBrdfLut() const {
        return m_brdf_lut.get();
    }

    UInt32 TextureManager::resolveAtlasIndex(const Texture2D* texture) const {
        if (!texture) { return 0; }
        if (texture->getDescriptorIndex() >= 0) {
            return static_cast<UInt32>(texture->getDescriptorIndex());
        }
        return texture->getSlot();
    }

    Bool TextureManager::createFallbackTexture() {
        DO_PROFILE_SCOPE_CATEGORY("TextureManager::createFallbackTexture", "startup");
        auto texture_desc = GfxTextureDesc()
            .setDimension(GfxTextureDimension::Texture2D)
            .setWidth(1)
            .setHeight(1)
            .setFormat(GfxFormat::RGBA8_UNORM)
            .setMipLevels(1)
            .enableAutomaticStateTracking(GfxResourceStates::ShaderResource)
            .setDebugName("Render TextureManager Fallback");

        const UByte white[4] = {255, 255, 255, 255};

        auto handle = m_gpu_texture_manager->createTexture(texture_desc);
        if (!handle) {
            DO_ERROR("TextureManager: fallback texture creation failed");
            return false;
        }

        auto fb_scope = create_scope<Texture2D>(ObjectID{UUID(0), 1});
        Texture2D* fb = fb_scope.get();
        fb->setName("<fallback>");
        fb->setDimensions(1, 1);
        fb->setGpuTextureManager(m_gpu_texture_manager);
        constexpr UInt32 slot = 0;
        fb->setSlot(slot);
        fb->setDescriptorIndex(static_cast<DescriptorIndex>(slot));
        m_next_texture_slot = 1;

        const auto cube_desc = GfxTextureDesc()
            .setDimension(GfxTextureDimension::TextureCube)
            .setWidth(1)
            .setHeight(1)
            .setArraySize(6)
            .setMipLevels(1)
            .setFormat(GfxFormat::RGBA8_UNORM)
            .enableAutomaticStateTracking(GfxResourceStates::ShaderResource)
            .setDebugName("Render TextureManager Fallback Cubemap");

        const UByte black[4] = {0, 0, 0, 0};

        auto cube_handle = m_gpu_texture_manager->createTexture(cube_desc);
        if (!cube_handle) {
            DO_ERROR("TextureManager: fallback cubemap creation failed");
            return false;
        }
        DynamicArray<GfxTextureManager::StartupUpload> startup_uploads{};
        startup_uploads.push_back({handle, 0, 0, white, 4});
        for (UInt32 face = 0; face < 6; ++face) {
            startup_uploads.push_back({cube_handle, 0, face, black, 4});
        }
        if (!m_gpu_texture_manager->submitStartupUploads(startup_uploads)) {
            DO_ERROR("TextureManager: fallback texture upload failed");
            return false;
        }

        if (RenderSettings::IsBindlessActive()) {
            const DescriptorIndex fallback_descriptor_index = m_gpu_texture_manager->createDescriptor(
                GetRenderResourceCommands(), handle, slot);
            if (fallback_descriptor_index != static_cast<DescriptorIndex>(slot)) {
                DO_ERROR("TextureManager: fallback descriptor slot allocation failed");
                return false;
            }
        }
        m_gpu_texture_manager->registerTexture(fb->getInstanceID(), handle, slot);

        auto cb_scope = create_scope<TextureCubemap>(ObjectID{UUID(0), 2});
        cb_scope->setFaceSize(1);
        cb_scope->setGpuTextureManager(m_gpu_texture_manager);
        m_gpu_texture_manager->registerTexture(cb_scope->getInstanceID(), cube_handle);
        m_fallback_texture2d = std::move(fb_scope);
        m_fallback_cubemap = std::move(cb_scope);
        DO_INFO("TextureManager: fallback 2D texture and cubemap created");
        return true;
    }

    Bool TextureManager::createBrdfLookupTexture() {
        DO_PROFILE_SCOPE_CATEGORY("TextureManager::createBrdfLookupTexture", "startup");
        constexpr UInt32 kLutSize = 128;
        constexpr UInt32 kSampleCount = 512;
        DynamicArray<Float> lut{};
        ibl_math::GenerateBrdfLookup(kLutSize, kSampleCount, lut);

        auto texture_desc = GfxTextureDesc()
            .setDimension(GfxTextureDimension::Texture2D)
            .setWidth(kLutSize)
            .setHeight(kLutSize)
            .setFormat(GfxFormat::RGBA32_FLOAT)
            .setMipLevels(1)
            .enableAutomaticStateTracking(GfxResourceStates::ShaderResource)
            .setDebugName("Render BRDF Lookup");

        auto handle = m_gpu_texture_manager->createTexture(texture_desc);
        if (!handle) {
            DO_ERROR("TextureManager: BRDF lookup texture creation failed");
            return false;
        }
        DynamicArray<GfxTextureManager::StartupUpload> startup_uploads{};
        startup_uploads.push_back(GfxTextureManager::StartupUpload{
            handle, 0, 0, lut.data(), static_cast<Size_t>(kLutSize) * 4u * sizeof(Float)});
        if (!m_gpu_texture_manager->submitStartupUploads(startup_uploads)) {
            DO_ERROR("TextureManager: BRDF lookup texture upload failed");
            return false;
        }
        auto lut_scope = create_scope<Texture2D>(ObjectID{UUID(0), 3});
        lut_scope->setName("<brdf_lut>");
        lut_scope->setDimensions(static_cast<Int32>(kLutSize), static_cast<Int32>(kLutSize));
        lut_scope->setGpuTextureManager(m_gpu_texture_manager);
        m_gpu_texture_manager->registerTexture(lut_scope->getInstanceID(), handle);
        m_brdf_lut = std::move(lut_scope);
        DO_INFO("TextureManager: BRDF lookup texture created ({}x{})", kLutSize, kLutSize);
        return true;
    }

    Bool TextureManager::prepareCubemapTexture(const CubemapAsset& asset, ResourceCommand& cmd,
                                               Int32& out_face_size, Vector4f out_irradiance_sh[9]) {
        constexpr UInt32 kFaceCount = 6;
        const auto& face_paths = asset.getFacePaths();
        if (face_paths.size() != kFaceCount) {
            DO_ERROR("TextureManager: cubemap asset '{}' must provide 6 faces, got {}",
                asset.getName(), face_paths.size());
            return false;
        }

        StaticArray<TextureBlob, kFaceCount> faces{};
        for (UInt32 face = 0; face < kFaceCount; ++face) {
            const FsPath path = CubemapAsset::ResolveFacePath(face_paths[face]);
            faces[face].load(String(path.generic_string()), false);
            if (!faces[face].isValid()) {
                DO_ERROR("TextureManager: failed to load cubemap face {} ('{}')", face, face_paths[face]);
                return false;
            }
            if (faces[face].width != faces[face].height ||
                (face > 0 && (faces[face].width != faces[0].width || faces[face].height != faces[0].height))) {
                DO_ERROR("TextureManager: cubemap face {} has incompatible dimensions ({}x{})",
                    face, faces[face].width, faces[face].height);
                return false;
            }
        }

        const UInt32 face_size = static_cast<UInt32>(faces[0].width);
        UInt32 mip_count = 1;
        while ((face_size >> mip_count) != 0) {
            ++mip_count;
        }
        cmd.type = ResourceCommandType::CreateTexture;
        cmd.texture_desc = GfxTextureDesc()
            .setDimension(GfxTextureDimension::TextureCube)
            .setWidth(face_size)
            .setHeight(face_size)
            .setArraySize(kFaceCount)
            .setMipLevels(mip_count)
            .setFormat(GfxFormat::RGBA32_FLOAT)
            .enableAutomaticStateTracking(GfxResourceStates::ShaderResource)
            .setDebugName(asset.getName());
        cmd.texture_uploads.reserve(static_cast<Size_t>(kFaceCount) * mip_count);

        DynamicArray<Float> filtered_faces[kFaceCount];
        Float sh_accum[9][3]{};
        const Float sh_texel_weight = 4.0f * 3.14159265358979f /
            (6.0f * static_cast<Float>(face_size) * static_cast<Float>(face_size));
        for (UInt32 face = 0; face < kFaceCount; ++face) {
            constexpr UInt32 kFaceRemap[kFaceCount] = {0, 1, 2, 3, 4, 5};
            constexpr UInt32 kFaceTransform[kFaceCount] = {1, 1, 2, 2, 1, 1};
            const UInt32 file = kFaceRemap[face];
            const UInt32 width = static_cast<UInt32>(faces[file].width);
            const UInt32 height = static_cast<UInt32>(faces[file].height);
            DynamicArray<Float> decoded{};
            const Float* source = nullptr;
            if (faces[file].is_hdr) {
                source = static_cast<const Float*>(faces[file].pixels);
            } else {
                mipgen::DecodeToLinearRgba(static_cast<const UByte*>(faces[file].pixels), false,
                    static_cast<Size_t>(width) * height, decoded);
                source = decoded.data();
            }
            DynamicArray<Float> transformed{};
            ibl_math::TransformCubemapFace(source, width, height, kFaceTransform[face], transformed);
            AppendTextureUpload(cmd, 0, face, static_cast<Size_t>(width) * 4u * sizeof(Float),
                                transformed.data(), transformed.size() * sizeof(Float));
            ibl_math::AccumulateDiffuseSH(transformed.data(), face, width, sh_texel_weight, sh_accum);
            filtered_faces[face] = std::move(transformed);
        }
        ibl_math::ConvolveDiffuseSH(sh_accum, out_irradiance_sh);

        UInt32 source_size = face_size;
        for (UInt32 mip = 1; mip < mip_count; ++mip) {
            const UInt32 destination_size = source_size >> 1;
            const Float roughness = static_cast<Float>(mip) / static_cast<Float>(mip_count - 1);
            DynamicArray<Float> current_faces[kFaceCount];
            for (UInt32 face = 0; face < kFaceCount; ++face) {
                current_faces[face].resize(static_cast<Size_t>(destination_size) * destination_size * 4u);
                ibl_math::PrefilterFaceGGX(current_faces[face].data(), filtered_faces,
                    source_size, face, destination_size, roughness);
                AppendTextureUpload(cmd, mip, face, static_cast<Size_t>(destination_size) * 4u * sizeof(Float),
                                    current_faces[face].data(), current_faces[face].size() * sizeof(Float));
            }
            for (UInt32 face = 0; face < kFaceCount; ++face) {
                filtered_faces[face] = std::move(current_faces[face]);
            }
            source_size = destination_size;
        }

        out_face_size = static_cast<Int32>(face_size);
        return true;
    }

} // dodoe
