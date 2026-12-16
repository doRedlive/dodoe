// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/window/window_manager.h"
#include "runtime/function/window/window.h"
#include <sol/sol.hpp>

namespace dodoe {

    static WindowManager* ResolveLuaWindowManager(const LuaWindowManagerHandle& handle) {
        WindowManager* manager = GetWindowManager();
        return manager && handle.manager == manager ? manager : nullptr;
    }

    static Window* ResolveLuaWindow(const LuaWindowHandle& handle) {
        WindowManager* manager = ResolveLuaWindowManager({handle.manager});
        if (!manager || !handle.window || manager->getWindow() != handle.window) {
            return nullptr;
        }
        return handle.window;
    }

    static sol::object MakeLuaWindow(sol::state_view lua, WindowManager* manager, Window* window) {
        if (!manager || !window) {
            return sol::make_object(lua, sol::lua_nil);
        }
        return sol::make_object(lua, LuaWindowHandle{manager, window});
    }

    void LuaScriptBindings::registerWindowBindings(sol::state_view lua, sol::table dodoe_api) {
        lua.new_usertype<LuaWindowHandle>("Window", sol::no_constructor,
            "isValid", [](const LuaWindowHandle& self) {
                return ResolveLuaWindow(self) != nullptr;
            },
            "isHostMode", [](const LuaWindowHandle& self) {
                Window* window = ResolveLuaWindow(self);
                return window && window->isHostMode();
            },
            "getWidth", [](const LuaWindowHandle& self) {
                Window* window = ResolveLuaWindow(self);
                return window ? window->getWidth() : 0;
            },
            "getHeight", [](const LuaWindowHandle& self) {
                Window* window = ResolveLuaWindow(self);
                return window ? window->getHeight() : 0;
            },
            "getPixelSize", [](const LuaWindowHandle& self) {
                Window* window = ResolveLuaWindow(self);
                return window ? window->getPixelSize() : Vector2i(0, 0);
            },
            "isMaximized", [](const LuaWindowHandle& self) {
                Window* window = ResolveLuaWindow(self);
                return window && window->isMaximized();
            },
            "maximize", [](const LuaWindowHandle& self) {
                if (Window* window = ResolveLuaWindow(self)) window->maximize();
            },
            "restore", [](const LuaWindowHandle& self) {
                if (Window* window = ResolveLuaWindow(self)) window->restore();
            },
            "setSize", [](const LuaWindowHandle& self, int width, int height) {
                if (Window* window = ResolveLuaWindow(self)) window->setSize(width, height);
            },
            "setPixelSize", [](const LuaWindowHandle& self, int width, int height) {
                if (Window* window = ResolveLuaWindow(self)) window->setPixelSize(width, height);
            });

        lua.new_usertype<LuaWindowManagerHandle>("WindowManager", sol::no_constructor,
            "isValid", [](const LuaWindowManagerHandle& self) {
                return ResolveLuaWindowManager(self) != nullptr;
            },
            "getWindow", [lua](const LuaWindowManagerHandle& self) -> sol::object {
                WindowManager* manager = ResolveLuaWindowManager(self);
                return manager ? MakeLuaWindow(lua, manager, manager->getWindow())
                               : sol::make_object(lua, sol::lua_nil);
            });

        dodoe_api.set_function("getWindowManager", [lua]() -> sol::object {
            WindowManager* manager = GetWindowManager();
            if (!manager) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, LuaWindowManagerHandle{manager});
        });
        dodoe_api.set_function("getWindow", [lua]() -> sol::object {
            WindowManager* manager = GetWindowManager();
            if (!manager) return sol::make_object(lua, sol::lua_nil);
            return MakeLuaWindow(lua, manager, manager->getWindow());
        });
    }

} // namespace dodoe

#endif
