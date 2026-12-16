// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/function/world/components/id_component.h"
#include "runtime/function/world/scene.h"
#include <sol/sol.hpp>

namespace dodoe {

    void LuaScriptBindings::registerEntityBindings(sol::state_view lua) {
        lua.new_usertype<ComponentType>("ComponentType", sol::no_constructor,
            "name", sol::readonly(&ComponentType::name));
        lua.new_usertype<Entity>("Entity", sol::no_constructor,
            "isValid", [](const Entity& entity) {
                return IsLuaEntityAlive(entity);
            },
            "getName", [](Entity entity) {
                return IsLuaEntityAlive(entity) && entity.hasComponent<IDComponent>()
                    ? std::string(entity.name())
                    : std::string{};
            },
            "getComponent", [this](const Entity& entity, const ComponentType& type) {
                return getComponent(entity, type);
            },
            "destroy", [](const Entity& entity) {
                if (!IsLuaEntityAlive(entity) || !entity.hasComponent<IDComponent>()) return false;
                entity.getScene()->destroyEntity(entity);
                return true;
            });
    }

} // namespace dodoe

#endif
