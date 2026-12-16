// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/function/world/components/id_component.h"
#include <sol/sol.hpp>

namespace dodoe {

    void LuaScriptBindings::registerSceneBindings(sol::state_view lua, sol::table dodoe_api) {
        sol::table scene_api = lua.create_table();
        scene_api.set_function("getName", [this]() -> std::string {
            Scene* scene = getActiveScene();
            return scene ? std::string(scene->getName()) : std::string{};
        });
        scene_api.set_function("findEntityByName", [this](const std::string& name) {
            return findEntityByName(String(name));
        });
        scene_api.set_function("findEntityByTag", [this](const std::string& tag) {
            return findEntityByTag(String(tag));
        });
        scene_api.set_function("createEntity", [this](const std::string& name) {
            return createEntity(String(name));
        });
        dodoe_api.set("scene", scene_api);
    }

    Scene* LuaScriptBindings::getActiveScene() const {
        World* world = GetWorld();
        return world ? world->getActiveScene() : nullptr;
    }

    sol::object LuaScriptBindings::findEntityByName(const String& name) {
        sol::state_view lua(m_state);
        Scene* scene = getActiveScene();
        if (!scene) return sol::make_object(lua, sol::lua_nil);
        Entity entity = scene->tryGetEntityByName(name);
        return entity.valid() && IsLuaEntityAlive(entity)
            ? sol::make_object(lua, entity)
            : sol::make_object(lua, sol::lua_nil);
    }

    sol::object LuaScriptBindings::findEntityByTag(const String& tag) {
        sol::state_view lua(m_state);
        Scene* scene = getActiveScene();
        if (!scene) return sol::make_object(lua, sol::lua_nil);
        Entity entity = scene->getEntityByTag(tag);
        return entity.valid()
            ? sol::make_object(lua, entity)
            : sol::make_object(lua, sol::lua_nil);
    }

    sol::object LuaScriptBindings::createEntity(const String& name) {
        sol::state_view lua(m_state);
        Scene* scene = getActiveScene();
        if (!scene) return sol::make_object(lua, sol::lua_nil);
        return sol::make_object(lua, scene->createEntity(name));
    }

} // namespace dodoe

#endif
