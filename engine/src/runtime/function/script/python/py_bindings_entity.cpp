// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/entity_requests.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/function/world/systems/physics2d_run_sys.h"
#include "runtime/core/utils/common.h"

namespace dodoe::py_bindings {

    static std::unordered_map<String, ComponentRegistry> s_component_registry{};

    const ComponentRegistry* FindComponentRegistry(const String& type_name) {
        const auto it = s_component_registry.find(type_name);
        if (it == s_component_registry.end()) { return nullptr; }
        return &it->second;
    }

    void RegisterComponentRegistry(const String& type_name, ComponentRegistry registry) {
        s_component_registry[type_name] = std::move(registry);
    }

    static void SetEntityParent(Entity child, Entity parent) {
        if (!child.valid() || child == parent) return;
        if (!child.hasComponent<HierarchyComponent>()) child.addComponent<HierarchyComponent>();
        auto& child_hierarchy = child.getComponent<HierarchyComponent>();
        Entity old_parent = child_hierarchy.parent;
        if (old_parent.valid() && old_parent.hasComponent<HierarchyComponent>()) {
            auto& old_children = old_parent.getComponent<HierarchyComponent>().children;
            old_children.erase(std::remove(old_children.begin(), old_children.end(), child), old_children.end());
            old_parent.getComponent<HierarchyComponent>().child_count = static_cast<int>(old_children.size());
        }
        if (!parent.valid()) {
            child_hierarchy.parent = Entity::NullEntity();
            child_hierarchy.parent_uuid = UUID{};
            child_hierarchy.dirty = true;
            return;
        }
        if (!parent.hasComponent<HierarchyComponent>()) parent.addComponent<HierarchyComponent>();
        child_hierarchy.parent = parent;
        child_hierarchy.parent_uuid = parent.uuid();
        child_hierarchy.dirty = true;
        auto& parent_hierarchy = parent.getComponent<HierarchyComponent>();
        if (std::find(parent_hierarchy.children.begin(), parent_hierarchy.children.end(), child) == parent_hierarchy.children.end()) {
            parent_hierarchy.children.push_back(child);
        }
        parent_hierarchy.child_count = static_cast<int>(parent_hierarchy.children.size());
        parent_hierarchy.dirty = true;
    }

    static Physics2DRunSystem* EntityPhysics2D() {
        World* world = GetWorld();
        return world ? world->findRuntimeSystem<Physics2DRunSystem>() : nullptr;
    }

    static void BindColor(py::module_& m) {
        py::class_<Color>(m, "Color")
            .def(py::init<>())
            .def(py::init<float, float, float, float>(), py::arg("r") = 1.0f, py::arg("g") = 1.0f, py::arg("b") = 1.0f, py::arg("a") = 1.0f)
            .def_readwrite("r", &Color::r)
            .def_readwrite("g", &Color::g)
            .def_readwrite("b", &Color::b)
            .def_readwrite("a", &Color::a)
            .def("convertToVec4", &Color::to_vec4)
            .def_static("createWhite", &Color::white)
            .def_static("createBlack", &Color::black)
            .def_static("createRed", &Color::red)
            .def_static("createGreen", &Color::green)
            .def_static("createBlue", &Color::blue)
            .def_static("createGray", &Color::gray);
    }

    static void BindEntity(py::module_& m) {
        py::class_<Entity>(m, "Entity")
            .def(py::init<>())
            .def("isValid", &Entity::valid)
            .def("getName", [](const Entity& self) -> String { return self.valid() ? self.name() : String{}; })
            .def("getId", [](const Entity& self) { return static_cast<UInt64>(self.uuid()); })
            .def_property_readonly("valid", &Entity::valid)
            .def_property_readonly("id", [](Entity& self) { return static_cast<UInt64>(self.uuid()); })
            .def_property_readonly("uuid", [](Entity& self) { return static_cast<UInt64>(self.uuid()); })
            .def_property("name",
                [](Entity& self) -> String { return self.valid() ? self.name() : String{}; },
                [](Entity& self, const String& value) {
                    if (self.hasComponent<IDComponent>()) self.getComponent<IDComponent>().setName(value);
                })
            .def_property("activeSelf",
                [](const Entity& self) { return self.activeSelf(); },
                [](Entity& self, Bool value) { self.setActive(value); })
            .def_property_readonly("activeInHierarchy", [](const Entity& self) { return self.activeInHierarchy(); })
            .def_property_readonly("scene", [](Entity& self) -> py::object {
                Scene* scene = self.getScene();
                if (!scene) return py::none();
                return py::cast(scene, py::return_value_policy::reference);
            })
            .def_property("parent",
                [](Entity& self) -> py::object {
                    if (!self.hasComponent<HierarchyComponent>()) return py::none();
                    Entity parent = self.getComponent<HierarchyComponent>().parent;
                    if (!parent.valid()) return py::none();
                    return py::cast(parent);
                },
                [](Entity& self, py::object value) {
                    if (value.is_none()) {
                        SetEntityParent(self, Entity());
                    } else {
                        SetEntityParent(self, value.cast<Entity>());
                    }
                })
            .def("setParent", [](Entity& self, py::object value) {
                if (value.is_none()) {
                    SetEntityParent(self, Entity());
                } else {
                    SetEntityParent(self, value.cast<Entity>());
                }
            })
            .def_property_readonly("children", [](Entity& self) {
                py::list result;
                if (self.hasComponent<HierarchyComponent>()) {
                    for (Entity child : self.getComponent<HierarchyComponent>().children) {
                        if (child.valid()) result.append(py::cast(child));
                    }
                }
                return result;
            })
            .def_property_readonly("childCount", [](const Entity& self) {
                if (!self.hasComponent<HierarchyComponent>()) return 0;
                return static_cast<int>(self.getComponent<HierarchyComponent>().children.size());
            })
            .def("addComponent", [](Entity& self, const String& type_name) -> py::object {
                const auto* reg = FindComponentRegistry(type_name);
                if (!reg) { throw py::key_error("unregistered component type: " + type_name); }
                return reg->add_func(self);
            })
            .def("getComponent", [](Entity& self, const String& type_name) -> py::object {
                const auto* reg = FindComponentRegistry(type_name);
                if (!reg) { return py::none(); }
                return reg->get_func(self);
            })
            .def("hasComponent", [](Entity& self, const String& type_name) -> bool {
                const auto* reg = FindComponentRegistry(type_name);
                if (!reg) { return false; }
                return reg->has_func(self);
            })
            .def("removeComponent", [](Entity& self, const String& type_name) {
                const auto* reg = FindComponentRegistry(type_name);
                if (!reg) { return; }
                reg->remove_func(self);
            })
            .def("addComponent", [](Entity& self, const ComponentType& type) -> py::object {
                const auto* reg = FindComponentRegistry(type.name);
                if (!reg) { throw py::key_error("unregistered component type: " + type.name); }
                return reg->add_func(self);
            })
            .def("getComponent", [](Entity& self, const ComponentType& type) -> py::object {
                const auto* reg = FindComponentRegistry(type.name);
                if (!reg || !self.valid()) return py::none();
                return reg->get_func(self);
            })
            .def("hasComponent", [](Entity& self, const ComponentType& type) {
                const auto* reg = FindComponentRegistry(type.name);
                return reg && self.valid() && reg->has_func(self);
            })
            .def("removeComponent", [](Entity& self, const ComponentType& type) {
                const auto* reg = FindComponentRegistry(type.name);
                if (reg && self.valid()) reg->remove_func(self);
            })
            .def("destroy", [](Entity& self) {
                if (Scene* scene = self.getScene()) scene->destroyEntity(self);
            })
            .def("enqueueDestroy", [](Entity& self) {
                if (World* world = GetWorld()) world->getCommandBuffer().destroyEntity(self.uuid());
            })
            .def("setLinearVelocity", [](Entity& self, const Vector2f& velocity) {
                setVelocity2d(self, velocity);
            })
            .def("getLinearVelocity", [](Entity& self) {
                Physics2DRunSystem* physics = EntityPhysics2D();
                Scene* scene = self.getScene();
                if (!physics || !scene) return Vector2f(0.0f);
                return physics->getBodyLinearVelocity(scene->registry(), self);
            })
            .def("getBodyPosition", [](Entity& self) {
                Physics2DRunSystem* physics = EntityPhysics2D();
                Scene* scene = self.getScene();
                if (!physics || !scene) return Vector2f(0.0f);
                return physics->getBodyPosition(scene->registry(), self);
            })
            .def("movePosition", [](Entity& self, const Vector2f& position) {
                Physics2DRunSystem* physics = EntityPhysics2D();
                Scene* scene = self.getScene();
                if (physics && scene) physics->moveBodyPosition(scene->registry(), self, position);
            })
            .def("applyForceToCenter", [](Entity& self, const Vector2f& force, const Bool wake) {
                (void)wake;
                applyForce2d(self, force);
            }, py::arg("force"), py::arg("wake") = true)
            .def("applyLinearImpulseToCenter", [](Entity& self, const Vector2f& impulse, const Bool wake) {
                (void)wake;
                applyImpulse2d(self, impulse);
            }, py::arg("impulse"), py::arg("wake") = true)
            .def("setVelocity", [](Entity& self, const Vector3f& velocity) {
                setVelocity3d(self, velocity);
            })
            .def("applyForce", [](Entity& self, const Vector3f& force) {
                applyForce3d(self, force);
            })
            .def("applyImpulse", [](Entity& self, const Vector3f& impulse) {
                applyImpulse3d(self, impulse);
            })
            .def("teleport", [](Entity& self, const Vector3f& position, const Quaternion& rotation) {
                teleportEntity(self, position, rotation);
            }, py::arg("position"), py::arg("rotation") = Quaternion(1.0f, 0.0f, 0.0f, 0.0f))
            .def("__bool__", [](const Entity& self) { return self.valid(); })
            .def("__eq__", [](const Entity& a, const Entity& b) { return a == b; });
    }

    void RegisterEntity(py::module_& m) {
        py::class_<ComponentType>(m, "ComponentType")
            .def_readonly("name", &ComponentType::name);
        m.def_submodule("components");
        BindColor(m);
        py::enum_<Rigidbody2DComponent::BodyType>(m, "RigidbodyBodyType")
            .value("Static", Rigidbody2DComponent::BodyType::Static)
            .value("Dynamic", Rigidbody2DComponent::BodyType::Dynamic)
            .value("Kinematic", Rigidbody2DComponent::BodyType::Kinematic)
            .export_values();
        py::enum_<RigidbodyComponent::BodyType>(m, "Rigidbody3DBodyType")
            .value("Static", RigidbodyComponent::BodyType::Static)
            .value("Dynamic", RigidbodyComponent::BodyType::Dynamic)
            .value("Kinematic", RigidbodyComponent::BodyType::Kinematic)
            .export_values();
        BindEntity(m);
    }

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
