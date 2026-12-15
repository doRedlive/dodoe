// do@Redlive

#pragma once

#include "runtime/core/layer/layer.h"
#include "runtime/core/utils/uuid.h"

namespace dodoe {
    class Texture2D;
}

namespace cutie {

    class RendererDecalTestLayer final : public dodoe::Layer {
        dodoe::Texture2D* m_decal_texture{nullptr};
        dodoe::DynamicArray<dodoe::UUID> m_created_decals{};
        bool m_input_map_registered{false};

    public:
        explicit RendererDecalTestLayer(const dodoe::String& name);
        ~RendererDecalTestLayer() override = default;

        void attach() override;
        void detach() override;
        void updateTick(float delta_time) override;
        void renderTick() override {}
    };

} // namespace cutie
