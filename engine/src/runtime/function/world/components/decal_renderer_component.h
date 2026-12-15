// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/render/texture/texture.h"

REFLECTION_TYPE(DecalRendererComponent)

namespace dodoe {

    STRUCT(DecalRendererComponent, WhiteListFields, ScriptBind) {
        REFLECTION_BODY(DecalRendererComponent)

        META(Enable)
        PPtr<Texture2D> texture{};
        META(Enable)
        Vector4f tint{1.0f, 1.0f, 1.0f, 1.0f};
        META(Enable)
        Float opacity{1.0f};
        META(Enable)
        Float projection_depth{0.2f};
        META(Enable)
        Float normal_fade{0.25f};
        META(Enable)
        Float edge_fade{0.05f};
        META(Enable)
        Bool enabled{true};
        Bool dirty{true};
    };

} // namespace dodoe
