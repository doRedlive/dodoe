// do@Redlive

#pragma once

#include "runtime/core/layer/layer.h"

namespace cutie {

    class RendererPythonTestLayer final : public dodoe::Layer {

    public:
        explicit RendererPythonTestLayer(const dodoe::String& name);
        ~RendererPythonTestLayer() override = default;

        void attach() override;
        void detach() override;
        void updateTick(float delta_time) override;
        void renderTick() override {}
    };

} // namespace cutie
