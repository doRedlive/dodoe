// do@Redlive

#pragma once

#include "dopch.h"

#include "render_object.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/render/texture/texture.h"

namespace dodoe {

    class DecalRenderObject final : public RenderObject {
        PPtr<Texture2D> m_texture{};
        Vector4f m_tint{1.0f, 1.0f, 1.0f, 1.0f};
        Float m_opacity{1.0f};
        Float m_projection_depth{0.2f};
        Float m_normal_fade{0.25f};
        Float m_edge_fade{0.05f};
        Bool m_visible{true};

    public:
        void setTexture(const PPtr<Texture2D>& texture) { m_texture = texture; }
        void setTint(const Vector4f& tint) { m_tint = tint; }
        void setOpacity(Float opacity) { m_opacity = opacity; }
        void setProjectionDepth(Float depth) { m_projection_depth = depth; }
        void setNormalFade(Float fade) { m_normal_fade = fade; }
        void setEdgeFade(Float fade) { m_edge_fade = fade; }
        void setVisible(Bool visible) { m_visible = visible; }

        [[nodiscard]] const PPtr<Texture2D>& getTexture() const { return m_texture; }
        [[nodiscard]] const Vector4f& getTint() const { return m_tint; }
        [[nodiscard]] Float getOpacity() const { return m_opacity; }
        [[nodiscard]] Float getProjectionDepth() const { return m_projection_depth; }
        [[nodiscard]] Float getNormalFade() const { return m_normal_fade; }
        [[nodiscard]] Float getEdgeFade() const { return m_edge_fade; }
        [[nodiscard]] Bool isVisible() const { return m_visible; }

        [[nodiscard]] RenderObjectType getRenderObjectType() const override { return RenderObjectType::Decal; }
        [[nodiscard]] RenderObjectDirtyFlags diff(const RenderObject& previous) const override;
    };

} // namespace dodoe
