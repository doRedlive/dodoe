// do@Redlive

#pragma once

#if defined(DODOE_LUA_ENABLED)

#include <sol/sol.hpp>

namespace dodoe {

    void RegisterLuaScriptObjectModel(sol::state_view lua);

} // namespace dodoe

#endif
