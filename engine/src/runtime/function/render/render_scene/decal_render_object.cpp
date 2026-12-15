// do@Redlive

#include "decal_render_object.h"

namespace dodoe {

    RenderObjectDirtyFlags DecalRenderObject::diff(const RenderObject& previous) const {
        if (getRenderObjectType() != previous.getRenderObjectType()) {
            return RenderObjectDirtyFlags::All;
        }

        const auto& prev = static_cast<const DecalRenderObject&>(previous);
        RenderObjectDirtyFlags flags = RenderObjectDirtyFlags::None;
        if (m_texture != prev.m_texture || m_tint != prev.m_tint || m_opacity != prev.m_opacity) {
            flags |= RenderObjectDirtyFlags::Materials;
        }
        if (m_projection_depth != prev.m_projection_depth ||
            m_normal_fade != prev.m_normal_fade ||
            m_edge_fade != prev.m_edge_fade) {
            flags |= RenderObjectDirtyFlags::ProxyData;
        }
        if (m_visible != prev.m_visible) {
            flags |= RenderObjectDirtyFlags::State;
        }
        return flags;
    }

} // namespace dodoe
