// do@Redlive

#include "lua_script_bindings.h"
#include "lua_resource_bindings.h"
#include "lua_script_object_model.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"

#if defined(DODOE_LUA_ENABLED)
#include <sol/sol.hpp>
#endif

namespace dodoe {

    void LuaScriptBindings::registerApi(lua_State* state) {
#if defined(DODOE_LUA_ENABLED)
        m_state = state;
        sol::state_view lua(m_state);
        registerEntityBindings(lua);

        sol::table dodoe_api = lua.create_named_table("dodoe");
        dodoe_api.set_function("logInfo", [this](const std::string& message) {
            log(String(message));
        });
        dodoe_api.set_function("logWarn", [this](const std::string& message) {
            warn(String(message));
        });
        dodoe_api.set_function("logError", [this](const std::string& message) {
            error(String(message));
        });

        registerSceneBindings(lua, dodoe_api);
        registerComponentBindings(lua, dodoe_api);

        RegisterLuaScriptObjectModel(lua);
        RegisterLuaResourceBindings(lua, dodoe_api);
#else
        (void)state;
#endif
    }

    void LuaScriptBindings::releaseState() {
        m_state = nullptr;
#if defined(DODOE_LUA_ENABLED)
        m_component_getters.clear();
#endif
    }

    bool IsLuaEntityAlive(const Entity& entity) {
        if (!entity.valid()) return false;
        Scene* scene = entity.getScene();
        World* world = GetWorld();
        return scene && world && world->containsScene(scene) && scene->registry().valid(entity.handle());
    }

#if defined(DODOE_LUA_ENABLED)
    sol::table LuaScriptBindings::createContext(const sol::object* game_object) {
        sol::state_view lua(m_state);
        sol::table context = lua.create_table();
        sol::table dodoe_api = lua["dodoe"];
        context.set("apiVersion", 1);
        context.set("dodoe", dodoe_api);
        context.set("scene", dodoe_api["scene"]);
        if (game_object && game_object->get_type() != sol::type::lua_nil &&
            game_object->get_type() != sol::type::none) {
            context.set("gameObject", *game_object);
        }
        return context;
    }

    sol::object LuaScriptBindings::getComponent(const Entity& entity, const ComponentType& type) const {
        sol::state_view lua(m_state);
        if (!IsLuaEntityAlive(entity)) return sol::make_object(lua, sol::lua_nil);
        const auto getter = m_component_getters.find(type.name);
        if (getter == m_component_getters.end()) return sol::make_object(lua, sol::lua_nil);
        return getter->second(entity);
    }

#endif

    void LuaScriptBindings::log(const String& message) const {
        DO_INFO("Lua: {}", message);
    }

    void LuaScriptBindings::warn(const String& message) const {
        DO_WARN("Lua: {}", message);
    }

    void LuaScriptBindings::error(const String& message) const {
        DO_ERROR("Lua: {}", message);
    }

} // namespace dodoe
