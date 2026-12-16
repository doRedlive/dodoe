#pragma once

#include "runtime\function\world\components\lua_script_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const LuaScriptComponent& instance);

template<>
LuaScriptComponent& Serializer::read(const Json& json_context, LuaScriptComponent& instance);

} // namespace dodoe


