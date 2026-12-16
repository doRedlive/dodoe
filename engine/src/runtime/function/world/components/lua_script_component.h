// do@Redlive

#pragma once

#include "dopch.h"
#include "runtime/core/meta/reflection/reflection.h"

REFLECTION_TYPE(LuaScriptComponent)

namespace dodoe {

    STRUCT(LuaScriptComponent, WhiteListFields) {
        REFLECTION_BODY(LuaScriptComponent)

        META(Enable)
        String script_path{};
        META(Enable)
        bool enabled{true};
        bool dirty{true};
    };

} // namespace dodoe
