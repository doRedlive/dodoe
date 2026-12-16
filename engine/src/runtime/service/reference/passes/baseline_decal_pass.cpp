// do@Redlive

#include "baseline_decal_pass.h"

#include "runtime/function/render/render_frame/frame_telemetry.h"
#include "runtime/function/render/render_scene/decal_render_object.h"
#include "runtime/function/render/render_scene/render_scene.h"
#include "runtime/function/render/render_view/render_view.h"
#include "runtime/function/render/shader/shader_parameter.h"
#include "runtime/service/reference/baseline_binding_layouts.h"
#include "runtime/service/reference/baseline_scene_textures.h"
#include "runtime/service/reference/baseline_shaders.h"
#include "runtime/core/math/math.h"

#include <algorithm>

namespace dodoe {

    namespace {
        constexpr UInt32 kSceneDepthSlot = shader_bindings::kPassBindingInput0;
        constexpr UInt32 kGBufferNormalSlot = shader_bindings::kPassBindingInput1;
        constexpr UInt32 kDecalTextureSlot = shader_bindings::kPassBindingInput2;

        struct BaselineDecalShaderData {
            Matrix4f inverse_view_projection{1.0f};
            Matrix4f world_to_decal{1.0f};
            Vector4f tint{1.0f};
            Vector4f parameters{0.2f, 0.25f, 0.05f, 1.0f};
        };
    }

    Bool BaselineDecalPass::initialize(const BaselinePassContext& context) {
        m_pass.initialize(context,
            BaselinePassLayoutBuilder{}
                .constantBuffer(shader_bindings::kPassBindingConstants)
                .texture(kSceneDepthSlot)
                .texture(kGBufferNormalSlot)
                .texture(kDecalTextureSlot)
                .sampler(shader_bindings::kPassBindingSampler)
                .build(),
            sizeof(BaselineDecalShaderData));
        return true;
    }

    void BaselineDecalPass::shutdown() {
        m_pass.shutdown();
    }

    void BaselineDecalPass::ensurePipeline(const cutie::FramebufferInfo& framebuffer_info) {
        m_pass.ensurePipeline(framebuffer_info, "reference/baseline_decal_pass.frag", false, true);
    }

    void BaselineDecalPass::render(const BaselineFrameContext& frame, RenderView& view, RenderScene& scene,
                                   const GfxViewportState& viewport_state) {
        if (!m_pass.isReady() || !frame.textures || !frame.command_list) {
            return;
        }

        const BaselineSceneTextures& textures = *frame.textures;
        const auto& decal_objects = scene.getDecalObjects();
        DynamicArray<const DecalRenderObject*> visible_decals;
        visible_decals.reserve(decal_objects.size());
        for (const auto& [id, decal] : decal_objects) {
            (void)id;
            if (decal && decal->isVisible() && decal->getTexture().getAs<Texture2D>()) {
                visible_decals.push_back(decal.get());
            }
        }
        std::sort(visible_decals.begin(), visible_decals.end(), [](const auto* lhs, const auto* rhs) {
            return static_cast<UInt64>(lhs->getUUID()) < static_cast<UInt64>(rhs->getUUID());
        });

        if (visible_decals.empty()) {
            return;
        }

        const Matrix4f inverse_view_projection = Math::Inverse(view.getViewProjectionMatrix());
        for (const DecalRenderObject* decal : visible_decals) {
            Texture2D* decal_texture = decal->getTexture().getAs<Texture2D>();
            if (!decal_texture) {
                continue;
            }
            const GfxTextureHandle texture = decal_texture->getGpuHandle();
            if (!texture || !texture->isGpuReady()) {
                continue;
            }

            frame.command_list->setTextureState(texture->getRHI(), GfxAllSubresources,
                GfxResourceStates::ShaderResource);
            frame.command_list->commitBarriers();

            BaselineDecalShaderData shader_data{};
            shader_data.inverse_view_projection = inverse_view_projection;
            shader_data.world_to_decal = Math::Inverse(decal->getWorldTransform());
            shader_data.tint = decal->getTint();
            shader_data.parameters = Vector4f(
                Math::Max(decal->getProjectionDepth(), 0.001f),
                Math::Max(decal->getNormalFade(), 0.0f),
                Math::Max(decal->getEdgeFade(), 0.0f),
                Math::Clamp(decal->getOpacity(), 0.0f, 1.0f));
            m_pass.writeConstants(&shader_data, sizeof(shader_data));

            GfxBindingSetDesc resources;
            resources.addItem(GfxBindingSetItem::Texture_SRV(kSceneDepthSlot,
                textures.getDepth()->getRHIHandle().Get()));
            resources.addItem(GfxBindingSetItem::Texture_SRV(kGBufferNormalSlot,
                textures.getGbufferA()->getRHIHandle().Get()));
            resources.addItem(GfxBindingSetItem::Texture_SRV(kDecalTextureSlot,
                texture->getRHIHandle().Get()));
            m_pass.draw(textures.getDecalFramebuffer(), viewport_state, resources);
        }
    }

} // namespace dodoe
