// do@Redlive

#include "lua_script_bindings.h"

#include "runtime/function/world/components/transform_component.h"

#if defined(DODOE_LUA_ENABLED)
#include <sol/sol.hpp>

namespace dodoe {

    void LuaScriptBindings::registerComponentBindings(sol::state_view lua, sol::table dodoe_api) {
        sol::table components = lua.create_table();
        dodoe_api.set("components", components);
#if defined(DODOE_LUA_COMPONENT_BINDINGS_GENERATED)
        RegisterLuaGeneratedComponents(*this, lua);
#else
        lua.new_usertype<Vector3f>("Vector3", sol::constructors<Vector3f(), Vector3f(float, float, float)>(),
            "x", &Vector3f::x, "y", &Vector3f::y, "z", &Vector3f::z);
        using TransformView = ComponentInstance<TransformComponent>;
        lua.new_usertype<TransformView>("TransformComponent", sol::no_constructor,
            "position", sol::property(
                [](const TransformView& view) {
                    const auto* component = view.get();
                    return component ? component->getPosition() : Vector3f{};
                },
                [](const TransformView& view, const Vector3f& value) {
                    if (auto* component = view.get()) component->setPosition(value);
                }),
            "rotation", sol::property(
                [](const TransformView& view) {
                    const auto* component = view.get();
                    return component ? component->getRotation() : Vector3f{};
                },
                [](const TransformView& view, const Vector3f& value) {
                    if (auto* component = view.get()) component->setRotation(value);
                }),
            "scale", sol::property(
                [](const TransformView& view) {
                    const auto* component = view.get();
                    return component ? component->getScale() : Vector3f{1.0f};
                },
                [](const TransformView& view, const Vector3f& value) {
                    if (auto* component = view.get()) component->setScale(value);
                }));
        registerComponentType<TransformComponent>(components, "TransformComponent");
#endif
    }

} // namespace dodoe

#endif
