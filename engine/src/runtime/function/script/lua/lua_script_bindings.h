// do@Redlive

#pragma once

#include "dopch.h"
#include "runtime/function/world/entity.h"

struct lua_State;

#if defined(DODOE_LUA_ENABLED)
#include <sol/sol.hpp>
#endif

namespace dodoe {

    class Scene;
    class World;
    class TimeSystem;
    class WindowManager;
    class Window;
    class InputManager;

    [[nodiscard]] bool IsLuaEntityAlive(const Entity& entity);

    struct LuaWorldHandle {
        World* world{nullptr};
    };

    struct LuaSceneHandle {
        World* world{nullptr};
        Scene* scene{nullptr};
    };

    struct LuaTimeSystemHandle {
        TimeSystem* time{nullptr};
    };

    struct LuaWindowManagerHandle {
        WindowManager* manager{nullptr};
    };

    struct LuaWindowHandle {
        WindowManager* manager{nullptr};
        Window* window{nullptr};
    };

    struct LuaInputManagerHandle {
        InputManager* manager{nullptr};
    };

    class LuaScriptBindings {
    public:
        struct ComponentType {
            std::string name;
        };

        template <typename T>
        struct ComponentInstance {
            mutable Entity entity{};

            [[nodiscard]] T* get() const {
                return IsLuaEntityAlive(entity) && entity.hasComponent<T>()
                    ? &entity.getComponent<T>()
                    : nullptr;
            }
        };

        LuaScriptBindings() = default;
        LuaScriptBindings(const LuaScriptBindings&) = delete;
        LuaScriptBindings& operator=(const LuaScriptBindings&) = delete;

        void registerApi(lua_State* state);
        void releaseState();

#if defined(DODOE_LUA_ENABLED)
        template <typename T>
        void registerComponentType(sol::table& components, const String& name) {
            m_component_getters.insert_or_assign(name, [this](const Entity& entity) {
                sol::state_view lua(m_state);
                if (!IsLuaEntityAlive(entity) || !entity.hasComponent<T>()) {
                    return sol::make_object(lua, sol::lua_nil);
                }
                return sol::make_object(lua, ComponentInstance<T>{entity});
            });
            components.set(std::string(name), ComponentType{std::string(name)});
        }
#endif

    private:
#if defined(DODOE_LUA_ENABLED)
        using ComponentGetter = std::function<sol::object(const Entity&)>;

        void registerEntityBindings(sol::state_view lua);
        void registerComponentBindings(sol::state_view lua, sol::table dodoe_api);
        void registerSceneBindings(sol::state_view lua, sol::table dodoe_api);
        void registerTimeBindings(sol::state_view lua, sol::table dodoe_api);
        void registerWindowBindings(sol::state_view lua, sol::table dodoe_api);
        void registerInputBindings(sol::state_view lua, sol::table dodoe_api);
        void clearInputSubscriptions();
        [[nodiscard]] sol::object wrapEntity(const Entity& entity) const;
        [[nodiscard]] sol::object getComponent(const Entity& entity, const ComponentType& type) const;
#endif
        void log(const String& message) const;
        void warn(const String& message) const;
        void error(const String& message) const;

        lua_State* m_state{nullptr};
#if defined(DODOE_LUA_ENABLED)
        UnorderedMap<String, ComponentGetter> m_component_getters{};
        UnorderedSet<UInt64> m_input_subscriptions{};
#endif
    };

#if defined(DODOE_LUA_COMPONENT_BINDINGS_GENERATED)
    void RegisterLuaGeneratedComponents(LuaScriptBindings& bindings, sol::state_view lua);
#endif

} // namespace dodoe
