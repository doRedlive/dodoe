// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/render/shader/descriptor_table_manager.h"

#include <limits>

namespace dodoe {

    class DescriptorTableManager;
    class RenderResourceService;
    class DrawCommandList;
    class Texture;
    struct ResourceCommand;

    class DODOE_API GfxTextureManager {
        UnorderedMap<InstanceID, GfxTextureHandle> m_textures{};
        DynamicArray<GfxTextureHandle> m_slots{};
        DescriptorTableManager* m_descriptor_table{nullptr};
        RenderResourceService* m_resource_service{nullptr};
        Bool m_bindless{false};

    public:
        struct StartupUpload {
            GfxTextureHandle texture{};
            UInt32 mip_level{0};
            UInt32 array_slice{0};
            const void* data{nullptr};
            Size_t row_pitch{0};
        };

        void initialize(DescriptorTableManager* descriptor_table, RenderResourceService* resource_service, Bool bindless);
        [[nodiscard]] GfxTextureHandle createTexture(const GfxTextureDesc& desc);
        [[nodiscard]] Bool submitStartupUploads(const DynamicArray<StartupUpload>& uploads);
        [[nodiscard]] DescriptorIndex createDescriptor(DrawCommandList& commands,
                                                       const GfxTextureHandle& texture, UInt32 slot);
        void registerTexture(InstanceID id, GfxTextureHandle texture,
                             UInt32 slot = (std::numeric_limits<UInt32>::max)());
        [[nodiscard]] Bool stageTexture(ResourceCommand& cmd);
        [[nodiscard]] GfxTextureHandle resolveTexture(InstanceID id) const;
        [[nodiscard]] GfxTextureHandle resolveSlot(UInt32 slot) const;
        void clear();
    };

} // namespace dodoe
