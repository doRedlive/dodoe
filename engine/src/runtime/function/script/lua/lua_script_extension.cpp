// do@Redlive

#include "lua_script_extension.h"

#include "runtime/core/project/project.h"

#if defined(DODOE_LUA_ENABLED)
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>
#endif

namespace dodoe {

    LuaScriptExtension::~LuaScriptExtension() {
        shutdown();
    }

    Bool LuaScriptExtension::initialize() {
#if defined(DODOE_LUA_ENABLED)
        if (m_state) {
            return true;
        }

        m_state = luaL_newstate();
        if (!m_state) {
            DO_ERROR("LuaScriptExtension: failed to create Lua state");
            return false;
        }

        sol::state_view lua(m_state);
        lua.open_libraries(sol::lib::base,
                           sol::lib::coroutine,
                           sol::lib::math,
                           sol::lib::string,
                           sol::lib::table,
                           sol::lib::utf8);

        m_bindings.registerApi(m_state);
        return true;
#else
        DO_WARN("LuaScriptExtension: Lua support is disabled at build time");
        return false;
#endif
    }

    void LuaScriptExtension::shutdown() {
#if defined(DODOE_LUA_ENABLED)
        m_main_script = sol::table{};
#endif
        m_bindings.releaseState();
#if defined(DODOE_LUA_ENABLED)
        if (m_state) {
            lua_close(m_state);
            m_state = nullptr;
        }
#endif
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();
    }

    void LuaScriptExtension::onRuntimeStart() {
#if defined(DODOE_LUA_ENABLED)
        if (!m_state) {
            DO_WARN("Lua runtime start skipped: Lua state is not initialized");
            return;
        }
        DO_INFO("Lua runtime started; searching for project Scripts/main.lua");
        loadMainScript();
        if (m_main_loaded) {
            m_main_started = invokeMainCallback("doStart");
            if (m_main_started) {
                DO_INFO("Lua main.lua doStart completed");
            }
        }
#endif
    }

    void LuaScriptExtension::onRuntimeUpdate(const float dt) {
#if defined(DODOE_LUA_ENABLED)
        if (m_main_started) invokeMainCallback("doUpdate", dt, true);
#else
        (void)dt;
#endif
    }

    void LuaScriptExtension::onRuntimeFixedUpdate(const float fixed_dt) {
#if defined(DODOE_LUA_ENABLED)
        if (m_main_started) invokeMainCallback("doFixedUpdate", fixed_dt, true);
#else
        (void)fixed_dt;
#endif
    }

    void LuaScriptExtension::onRuntimeFinalize() {
#if defined(DODOE_LUA_ENABLED)
        if (m_main_started) invokeMainCallback("doFinalize");
        m_main_script = sol::table{};
#endif
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();
    }

    void LuaScriptExtension::loadMainScript() {
#if defined(DODOE_LUA_ENABLED)
        m_main_script = sol::table{};
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();

        if (!Project::ActiveProject()) return;
        const FsPath path = (Project::AssetDirectory() / "Scripts" / "main.lua").lexically_normal();
        DO_INFO("Loading Lua main script '{}'", path.string());
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || error) {
            DO_WARN("Lua main.lua was not found at '{}'", path.string());
            return;
        }

        sol::state_view lua(m_state);
        sol::environment environment(lua, sol::create, lua.globals());
        sol::protected_function_result result = lua.safe_script_file(
            path.string(), environment, sol::script_pass_on_error);
        if (!result.valid()) {
            sol::error script_error = result;
            DO_ERROR("Lua main script '{}' failed to load: {}", path.string(), script_error.what());
            return;
        }

        sol::object module = result.get<sol::object>();
        if (module.get_type() == sol::type::table) {
            m_main_script = module.as<sol::table>();
        } else {
            m_main_script = environment;
        }

        for (const char* callback_name : {"doStart", "doUpdate", "doFixedUpdate", "doFinalize"}) {
            sol::object callback = m_main_script[callback_name];
            if (callback.get_type() != sol::type::lua_nil && callback.get_type() != sol::type::function) {
                DO_ERROR("Lua main script '{}' callback '{}' must be a function", path.string(), callback_name);
                m_main_script = sol::table{};
                return;
            }
        }
        m_main_loaded = true;
        DO_INFO("Lua main script '{}' loaded", path.string());
#endif
    }

    Bool LuaScriptExtension::invokeMainCallback(const char* callback_name, const float dt, const bool pass_dt) {
#if defined(DODOE_LUA_ENABLED)
        if (!m_state || !m_main_loaded || m_failed_callbacks.find(callback_name) != m_failed_callbacks.end()) {
            return false;
        }

        sol::object callback_object = m_main_script[callback_name];
        if (callback_object.get_type() == sol::type::lua_nil) return true;
        if (callback_object.get_type() != sol::type::function) return false;

        sol::table context = m_bindings.createContext();
        sol::protected_function callback = callback_object.as<sol::protected_function>();
        sol::protected_function_result result = pass_dt ? callback(context, dt) : callback(context);
        if (!result.valid()) {
            sol::error script_error = result;
            DO_ERROR("Lua main callback '{}' failed:\n{}", callback_name, script_error.what());
            m_failed_callbacks.emplace(callback_name);
            return false;
        }
        return true;
#else
        (void)callback_name;
        (void)dt;
        (void)pass_dt;
        return false;
#endif
    }

    Bool LuaScriptExtension::executeFile(const FsPath& path) {
#if defined(DODOE_LUA_ENABLED)
        if (!m_state) {
            DO_ERROR("LuaScriptExtension::executeFile: Lua state is not initialized");
            return false;
        }

        sol::state_view lua(m_state);
        sol::protected_function_result result = lua.safe_script_file(path.string(), sol::script_pass_on_error);
        if (!result.valid()) {
            sol::error error = result;
            DO_ERROR("Lua script '{}' failed: {}", path.string(), error.what());
            return false;
        }
        return true;
#else
        (void)path;
        return false;
#endif
    }

} // namespace dodoe
