// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/function/world/components/id_component.h"
#include "runtime/function/world/components/tag_component.h"
#include <sol/sol.hpp>

namespace dodoe {

    static World* ResolveLuaWorld(const LuaWorldHandle& handle) {
        World* world = GetWorld();
        return world && handle.world == world ? world : nullptr;
    }

    static Scene* ResolveLuaScene(const LuaSceneHandle& handle) {
        World* world = ResolveLuaWorld({handle.world});
        if (!world || !handle.scene || !world->containsScene(handle.scene)) {
            return nullptr;
        }
        return handle.scene;
    }

    static sol::object MakeLuaScene(sol::state_view lua, World* world, Scene* scene) {
        if (!world || !scene) {
            return sol::make_object(lua, sol::lua_nil);
        }
        return sol::make_object(lua, LuaSceneHandle{world, scene});
    }

    void LuaScriptBindings::registerSceneBindings(sol::state_view lua, sol::table dodoe_api) {
        lua.new_usertype<LuaSceneHandle>("Scene", sol::no_constructor,
            "isValid", [](const LuaSceneHandle& self) {
                return ResolveLuaScene(self) != nullptr;
            },
            "getName", [](const LuaSceneHandle& self) -> std::string {
                const Scene* scene = ResolveLuaScene(self);
                return scene ? std::string(scene->getName()) : std::string{};
            },
            "setName", [](const LuaSceneHandle& self, const std::string& name) {
                Scene* scene = ResolveLuaScene(self);
                if (scene) scene->setName(String(name));
            },
            "createEntity", [this](const LuaSceneHandle& self, const std::string& name) -> sol::object {
                Scene* scene = ResolveLuaScene(self);
                if (!scene) return sol::make_object(sol::state_view(m_state), sol::lua_nil);
                return wrapEntity(scene->createEntity(String(name)));
            },
            "findEntityByName", [this](const LuaSceneHandle& self, const std::string& name) -> sol::object {
                Scene* scene = ResolveLuaScene(self);
                if (!scene) return sol::make_object(sol::state_view(m_state), sol::lua_nil);
                return wrapEntity(scene->tryGetEntityByName(String(name)));
            },
            "findEntityByTag", [this](const LuaSceneHandle& self, const std::string& tag) -> sol::object {
                Scene* scene = ResolveLuaScene(self);
                if (!scene) return sol::make_object(sol::state_view(m_state), sol::lua_nil);
                for (Entity entity : scene->getEntities()) {
                    if (!entity.valid() || !entity.hasComponent<TagComponent>()) continue;
                    if (entity.getComponent<TagComponent>().tag == tag) {
                        return wrapEntity(entity);
                    }
                }
                return sol::make_object(sol::state_view(m_state), sol::lua_nil);
            },
            "findEntitiesByTag", [this](const LuaSceneHandle& self, const std::string& tag) -> sol::table {
                sol::state_view state = sol::state_view(m_state);
                sol::table result = state.create_table();
                Scene* scene = ResolveLuaScene(self);
                if (!scene) return result;
                int index = 1;
                for (Entity entity : scene->getEntities()) {
                    if (!entity.valid() || !entity.hasComponent<TagComponent>()) continue;
                    if (entity.getComponent<TagComponent>().tag != tag) continue;
                    result[index++] = wrapEntity(entity);
                }
                return result;
            },
            "getEntities", [this](const LuaSceneHandle& self) -> sol::table {
                sol::state_view state = sol::state_view(m_state);
                sol::table result = state.create_table();
                Scene* scene = ResolveLuaScene(self);
                if (!scene) return result;
                int index = 1;
                for (Entity entity : scene->getEntities()) {
                    if (!entity.valid()) continue;
                    result[index++] = wrapEntity(entity);
                }
                return result;
            },
            "save", [](const LuaSceneHandle& self) {
                Scene* scene = ResolveLuaScene(self);
                if (!scene) return false;
                scene->save();
                return true;
            });

        lua.new_usertype<LuaWorldHandle>("World", sol::no_constructor,
            "isValid", [](const LuaWorldHandle& self) {
                return ResolveLuaWorld(self) != nullptr;
            },
            "getName", [](const LuaWorldHandle& self) -> std::string {
                const World* world = ResolveLuaWorld(self);
                return world ? std::string(world->getName()) : std::string{};
            },
            "getActiveScene", [lua](const LuaWorldHandle& self) -> sol::object {
                World* world = ResolveLuaWorld(self);
                return world ? MakeLuaScene(lua, world, world->getActiveScene())
                             : sol::make_object(lua, sol::lua_nil);
            },
            "getActiveSceneName", [](const LuaWorldHandle& self) -> std::string {
                World* world = ResolveLuaWorld(self);
                Scene* scene = world ? world->getActiveScene() : nullptr;
                return scene ? std::string(scene->getName()) : std::string{};
            },
            "getScene", [lua](const LuaWorldHandle& self, const std::string& name) -> sol::object {
                World* world = ResolveLuaWorld(self);
                return world ? MakeLuaScene(lua, world, world->getScene(String(name)))
                             : sol::make_object(lua, sol::lua_nil);
            },
            "createScene", [lua](const LuaWorldHandle& self, const std::string& name) -> sol::object {
                World* world = ResolveLuaWorld(self);
                return world ? MakeLuaScene(lua, world, world->createScene(String(name)))
                             : sol::make_object(lua, sol::lua_nil);
            },
            "deleteScene", [](const LuaWorldHandle& self, const std::string& name) {
                World* world = ResolveLuaWorld(self);
                if (world) world->deleteScene(String(name));
            },
            "loadScene", [lua](const LuaWorldHandle& self, const std::string& name) -> sol::object {
                World* world = ResolveLuaWorld(self);
                return world ? MakeLuaScene(lua, world, world->loadScene(String(name)))
                             : sol::make_object(lua, sol::lua_nil);
            },
            "unloadScene", [](const LuaWorldHandle& self, const std::string& name) {
                World* world = ResolveLuaWorld(self);
                if (world) world->unloadScene(String(name));
            },
            "activateScene", [](const LuaWorldHandle& self, const std::string& name) {
                World* world = ResolveLuaWorld(self);
                if (world) world->activateScene(String(name));
            },
            "deactivateScene", [](const LuaWorldHandle& self, const std::string& name) {
                World* world = ResolveLuaWorld(self);
                if (world) world->deactivateScene(String(name));
            },
            "setActiveScene", [](const LuaWorldHandle& self, const sol::object& scene_object) {
                World* world = ResolveLuaWorld(self);
                Scene* scene = nullptr;
                if (scene_object.is<LuaSceneHandle>()) {
                    scene = ResolveLuaScene(scene_object.as<LuaSceneHandle>());
                }
                if (world) world->setActiveScene(scene);
            },
            "saveActiveScene", [](const LuaWorldHandle& self) {
                World* world = ResolveLuaWorld(self);
                Scene* scene = world ? world->getActiveScene() : nullptr;
                if (!scene) return false;
                world->flushCommandBuffer();
                scene->save();
                return true;
            },
            "flushCommandBuffer", [](const LuaWorldHandle& self) {
                World* world = ResolveLuaWorld(self);
                if (world) world->flushCommandBuffer();
            });

        dodoe_api.set_function("getWorld", [lua]() -> sol::object {
            World* world = GetWorld();
            if (!world) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, LuaWorldHandle{world});
        });
    }

} // namespace dodoe

#endif
