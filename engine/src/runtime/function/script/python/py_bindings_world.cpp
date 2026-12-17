// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/world.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/registry.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/components.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/asset/asset_manager.h"
#include "runtime/service/world/scene_importer.h"

#include <chrono>

namespace dodoe::py_bindings {

    static std::mutex s_sceneLoadMutex{};
    static int s_sceneLoadNextToken{1};
    static UnorderedMap<int, std::future<Scene*>> s_sceneLoadFutures{};

    static int StartAsyncSceneLoad(World& world, const String& name, LoadSceneMode mode) {
        if (name.empty()) return -1;
        auto future = world.loadSceneAsync(name, mode);
        const int token = s_sceneLoadNextToken++;
        std::lock_guard<std::mutex> lock(s_sceneLoadMutex);
        s_sceneLoadFutures[token] = std::move(future);
        return token;
    }

    static bool IsAsyncSceneLoadComplete(int token) {
        std::lock_guard<std::mutex> lock(s_sceneLoadMutex);
        auto it = s_sceneLoadFutures.find(token);
        if (it == s_sceneLoadFutures.end()) return false;
        if (it->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            (void)it->second.get();
            s_sceneLoadFutures.erase(it);
            return true;
        }
        return false;
    }

    static Entity FindSceneEntityByName(Scene& scene, const String& name) {
        for (Entity entity : scene.getEntities()) {
            if (!entity.valid()) continue;
            if (entity.hasComponent<IDComponent>() && entity.getComponent<IDComponent>().name == name) {
                return entity;
            }
            if (entity.hasComponent<TagComponent>() && entity.getComponent<TagComponent>().tag == name) {
                return entity;
            }
        }
        return Entity();
    }

    static Entity FindSceneEntityByTag(Scene& scene, const String& tag) {
        for (Entity entity : scene.getEntities()) {
            if (entity.valid() && entity.hasComponent<TagComponent>() &&
                entity.getComponent<TagComponent>().tag == tag) {
                return entity;
            }
        }
        return Entity();
    }

    static py::list SceneEntitiesToPython(const DynamicArray<Entity>& entities) {
        py::list result;
        for (Entity entity : entities) result.append(py::cast(entity));
        return result;
    }

    static py::list SceneEntitiesByTag(Scene& scene, const String& tag) {
        py::list result;
        for (Entity entity : scene.getEntitiesByTag(tag)) result.append(py::cast(entity));
        return result;
    }

    void RegisterWorld(py::module_& m) {
        py::enum_<LoadSceneMode>(m, "LoadSceneMode")
            .value("Single", LoadSceneMode::Single)
            .value("Additive", LoadSceneMode::Additive)
            .export_values();

        py::class_<Registry>(m, "Registry")
            .def("createEntity", &Registry::create)
            .def("destroyEntity", [](Registry& reg, const Entity& entity) { reg.destroy(entity); })
            .def("isEntityValid", [](Registry& reg, const Entity& entity) { return reg.valid(entity); })
            .def("clear", &Registry::clear);

        py::class_<Scene>(m, "Scene")
            .def("isValid", [](Scene& scene) {
                World* world = GetWorld();
                return world && world->containsScene(&scene);
            })
            .def("getName", &Scene::getName)
            .def("setName", &Scene::setName)
            .def_property("name",
                [](Scene& s) -> const String& { return s.getName(); },
                &Scene::setName)
            .def("createEntityWithUUID",
                [](Scene& scene, UInt64 uuid, const String& name) -> Entity {
                    return scene.createEntity(UUID(uuid), name);
                }, py::arg("uuid"), py::arg("name") = String("Entity"))
            .def("getEntity", &Scene::getEntity)
            .def("getEntityByUUID",
                [](Scene& scene, UInt64 uuid) -> Entity { return scene.tryGetEntityByUUID(UUID(uuid)); })
            .def("tryGetEntityByUUID",
                [](Scene& scene, UInt64 uuid) -> Entity { return scene.tryGetEntityByUUID(UUID(uuid)); })
            .def("findEntityById",
                [](Scene& scene, UInt64 uuid) -> Entity { return scene.tryGetEntityByUUID(UUID(uuid)); })
            .def("getRegistry", [](Scene& scene) -> Registry* { return &scene.registry(); },
                py::return_value_policy::reference)
            .def("save", [](Scene& scene) {
                scene.save();
                return true;
            })
            .def("createEntity", [](Scene& scene, const String& name) { return scene.createEntity(name); },
                py::arg("name") = String("Entity"))
            .def("findEntityByName", [](Scene& scene, const String& name) {
                return FindSceneEntityByName(scene, name);
            })
            .def("findEntityByTag", [](Scene& scene, const String& tag) {
                return FindSceneEntityByTag(scene, tag);
            })
            .def("findEntitiesByTag", [](Scene& scene, const String& tag) {
                return SceneEntitiesByTag(scene, tag);
            })
            .def("getEntities", [](Scene& scene) { return SceneEntitiesToPython(scene.getEntities()); })
            .def("destroyEntity", &Scene::destroyEntity);

        py::class_<World>(m, "World")
            .def_property_readonly("name", &World::getName)
            .def_property("activeScene",
                [](World& world) -> py::object {
                    Scene* scene = world.getActiveScene();
                    if (!scene) return py::none();
                    return py::cast(scene, py::return_value_policy::reference);
                },
                [](World& world, py::object value) {
                    if (value.is_none()) {
                        world.setActiveScene(nullptr);
                    } else {
                        world.setActiveScene(value.cast<Scene*>());
                    }
                })
            .def_property_readonly("activeSceneName", [](World& world) {
                Scene* scene = world.getActiveScene();
                return scene ? scene->getName() : String{};
            })
            .def("loadSceneAsync",
                [](World& world, const String& name, LoadSceneMode mode) {
                    return StartAsyncSceneLoad(world, name, mode);
                },
                py::arg("name"), py::arg("mode") = LoadSceneMode::Single)
            .def("isLoadComplete",
                [](World&, int token) { return IsAsyncSceneLoadComplete(token); },
                py::arg("token"))
            .def("drainAsyncCompletions", &World::drainAsyncCompletions)
            .def("flushCommandBuffer", &World::flushCommandBuffer)
            .def("saveActiveScene", [](World& world) {
                Scene* scene = world.getActiveScene();
                if (!scene) return false;
                world.flushCommandBuffer();
                scene->save();
                return true;
            })
            .def("importModel", [](World&, const String& path) {
                const String resolved = ResolveAssetPath(path);
                if (auto* asset_manager = ResourceManager::Self().getAssetManager()) {
                    (void)asset_manager->ensureImported(resolved);
                }
                SceneImporter::ImportModel(resolved);
            })
            .def("importPrefab", [](World&, const String& path) -> Entity {
                return SceneImporter::ImportPrefab(ResolveAssetPath(path));
            })
            .def("exportPrefab", [](World& world, UInt64 root_uuid, const String& path) {
                Scene* scene = world.getActiveScene();
                if (!scene) return false;
                Entity root = scene->tryGetEntityByUUID(UUID(root_uuid));
                if (!root.valid()) return false;
                return SceneImporter::ExportPrefab(ResolveAssetPath(path), root).isValid();
            })
            .def("dumpHierarchy", [](World& world) {
                py::list result;
                Scene* scene = world.getActiveScene();
                if (!scene) return result;
                for (Entity entity : scene->getEntities()) {
                    if (!entity.valid()) continue;
                    py::dict item;
                    item["uuid"] = static_cast<UInt64>(entity.uuid());
                    item["name"] = entity.name();
                    if (entity.hasComponent<HierarchyComponent>()) {
                        const auto& hierarchy = entity.getComponent<HierarchyComponent>();
                        if (hierarchy.parent_uuid.isValid()) {
                            item["parent"] = static_cast<UInt64>(hierarchy.parent_uuid);
                        }
                    }
                    if (entity.hasComponent<TransformComponent>()) {
                        const auto& transform = entity.getComponent<TransformComponent>();
                        item["pos"] = py::cast(transform.position);
                        item["rot"] = py::cast(transform.rotation);
                        item["scale"] = py::cast(transform.scale);
                    }
                    if (entity.hasComponent<MeshRendererComponent>()) {
                        item["section"] = entity.getComponent<MeshRendererComponent>().section_index;
                    }
                    result.append(item);
                }
                return result;
            })
            .def("isValid", [](World& world) { return GetWorld() == &world; })
            .def("getName", &World::getName)
            .def("getActiveScene", &World::getActiveScene, py::return_value_policy::reference)
            .def("getActiveSceneName", [](World& world) {
                Scene* scene = world.getActiveScene();
                return scene ? scene->getName() : String{};
            })
            .def("getScene", &World::getScene, py::return_value_policy::reference)
            .def("createScene", &World::createScene, py::return_value_policy::reference_internal)
            .def("deleteScene", &World::deleteScene)
            .def("loadScene", [](World& world, const String& name, LoadSceneMode mode) {
                return world.loadScene(name, mode);
            }, py::arg("name"), py::arg("mode") = LoadSceneMode::Single,
                py::return_value_policy::reference_internal)
            .def("unloadScene", &World::unloadScene)
            .def("activateScene", &World::activateScene)
            .def("deactivateScene", &World::deactivateScene);

        m.def("getWorld", []() -> World* { return GetWorld(); },
            py::return_value_policy::reference);
        m.def("getActiveScene", []() -> Scene* {
            World* world = GetWorld();
            return world ? world->getActiveScene() : nullptr;
        }, py::return_value_policy::reference);
        m.def("createEntity", [](const String& name) -> Entity {
            World* world = GetWorld();
            Scene* scene = world ? world->getActiveScene() : nullptr;
            return scene ? scene->createEntity(name) : Entity();
        }, py::arg("name") = String("Entity"));
        m.def("destroyEntity", [](Entity entity) {
            if (Scene* scene = entity.getScene()) scene->destroyEntity(entity);
        });
    }

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
