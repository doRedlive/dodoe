// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/time/time_system.h"
#include <sol/sol.hpp>

namespace dodoe {

    static TimeSystem* ResolveLuaTimeSystem(const LuaTimeSystemHandle& handle) {
        TimeSystem* time = GetTimeSystem();
        return time && handle.time == time ? time : nullptr;
    }

    void LuaScriptBindings::registerTimeBindings(sol::state_view lua, sol::table dodoe_api) {
        lua.new_usertype<LuaTimeSystemHandle>("TimeSystem", sol::no_constructor,
            "isValid", [](const LuaTimeSystemHandle& self) {
                return ResolveLuaTimeSystem(self) != nullptr;
            },
            "getDeltaTime", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getDeltaTime() : 0.0f;
            },
            "getUnscaledDeltaTime", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getUnscaledDeltaTime() : 0.0f;
            },
            "getCurrentTime", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getCurrentTime() : 0.0f;
            },
            "getTimeScale", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getTimeScale() : 1.0f;
            },
            "setTimeScale", [](const LuaTimeSystemHandle& self, float scale) {
                if (TimeSystem* time = ResolveLuaTimeSystem(self)) time->setTimeScale(scale);
            },
            "getTargetFps", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getTargetFps() : -1;
            },
            "setTargetFps", [](const LuaTimeSystemHandle& self, int fps) {
                if (TimeSystem* time = ResolveLuaTimeSystem(self)) time->setTargetFps(fps);
            },
            "getFps", [](const LuaTimeSystemHandle& self) {
                TimeSystem* time = ResolveLuaTimeSystem(self);
                return time ? time->getFps() : 0;
            },
            "getSteadyTimeMs", []() {
                return TimeSystem::GetSteadyTimeMs();
            },
            "getSteadyTimeUs", []() {
                return TimeSystem::GetSteadyTimeUs();
            });

        dodoe_api.set_function("getTimeSystem", [lua]() -> sol::object {
            TimeSystem* time = GetTimeSystem();
            if (!time) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, LuaTimeSystemHandle{time});
        });
    }

} // namespace dodoe

#endif
