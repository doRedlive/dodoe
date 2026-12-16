// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/physics/physics2d_backend.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/registry.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/function/world/systems/physics2d_run_sys.h"

#include <cmath>

namespace dodoe::py_bindings {

    struct ColliderDistance2D {
        Vector2f point_a{};
        Vector2f point_b{};
        Vector2f normal{};
        float distance{0.0f};
        bool is_valid{false};
        [[nodiscard]] bool is_overlapped() const { return distance < 0.0f; }
    };

    static Scene* ActiveScene() {
        World* world = GetWorld();
        return world ? world->getActiveScene() : nullptr;
    }

    static Physics2DRunSystem* ActivePhysics2D() {
        World* world = GetWorld();
        return world ? world->findRuntimeSystem<Physics2DRunSystem>() : nullptr;
    }

    static Entity EntityFromPhysicsKey(Scene* scene, UInt32 key) {
        if (!scene || key == 0) return Entity();
        const entt::entity handle = static_cast<entt::entity>(key);
        if (!scene->registry().valid(handle)) return Entity();
        return Entity(scene, handle);
    }

    static DynamicArray<RaycastHit2D> RunRaycast(const Vector2f& origin, const Vector2f& direction,
                                                 float distance, UInt32 layerMask) {
        DynamicArray<RaycastHit2D> hits;
        Scene* scene = ActiveScene();
        Physics2DRunSystem* physics = ActivePhysics2D();
        if (!scene || !physics) return hits;
        physics->raycast(scene->registry(), origin, direction, distance,
                         Query2DFilter{1u, layerMask}, hits);
        return hits;
    }

    static DynamicArray<RaycastHit2D> RunBoxCast(const Vector2f& center, const Vector2f& size, float angle,
                                                 const Vector2f& direction, float distance, UInt32 layerMask) {
        DynamicArray<RaycastHit2D> hits;
        Scene* scene = ActiveScene();
        Physics2DRunSystem* physics = ActivePhysics2D();
        if (!scene || !physics) return hits;
        physics->boxCast(scene->registry(), center, size * 0.5f, angle, direction, distance,
                         Query2DFilter{1u, layerMask}, hits);
        return hits;
    }

    static py::list HitsToPython(const DynamicArray<RaycastHit2D>& hits) {
        py::list result;
        for (const RaycastHit2D& hit : hits) result.append(py::cast(hit));
        return result;
    }

    static py::object FirstHitToPython(const DynamicArray<RaycastHit2D>& hits) {
        if (hits.empty()) return py::none();
        return py::cast(hits[0]);
    }

    static py::list EntitiesToPython(const DynamicArray<UInt32>& keys) {
        py::list result;
        Scene* scene = ActiveScene();
        for (UInt32 key : keys) {
            Entity entity = EntityFromPhysicsKey(scene, key);
            if (entity.valid()) result.append(py::cast(entity));
        }
        return result;
    }

    void RegisterPhysics(py::module_& m) {
        py::enum_<Contact2DPhase>(m, "Contact2DPhase")
            .value("Begin", Contact2DPhase::Begin)
            .value("End", Contact2DPhase::End)
            .value("Hit", Contact2DPhase::Hit)
            .export_values();

        py::class_<RaycastHit2D>(m, "RaycastHit2D")
            .def_property_readonly("entity", [](const RaycastHit2D& hit) -> py::object {
                Entity entity = EntityFromPhysicsKey(ActiveScene(), hit.entity);
                if (!entity.valid()) return py::none();
                return py::cast(entity);
            })
            .def_property_readonly("uuid", [](const RaycastHit2D& hit) -> UInt64 {
                Entity entity = EntityFromPhysicsKey(ActiveScene(), hit.entity);
                return entity.valid() ? static_cast<UInt64>(entity.uuid()) : 0;
            })
            .def_property_readonly("point", [](const RaycastHit2D& hit) { return hit.point; })
            .def_property_readonly("normal", [](const RaycastHit2D& hit) { return hit.normal; })
            .def_property_readonly("fraction", [](const RaycastHit2D& hit) { return hit.fraction; });

        py::class_<Collision2DEvent>(m, "Collision2DEvent")
            .def_property_readonly("entity_a", [](const Collision2DEvent& event) -> py::object {
                Entity entity = EntityFromPhysicsKey(ActiveScene(), event.entity_a);
                if (!entity.valid()) return py::none();
                return py::cast(entity);
            })
            .def_property_readonly("entity_b", [](const Collision2DEvent& event) -> py::object {
                Entity entity = EntityFromPhysicsKey(ActiveScene(), event.entity_b);
                if (!entity.valid()) return py::none();
                return py::cast(entity);
            })
            .def_property_readonly("uuid_a", [](const Collision2DEvent& event) -> UInt64 {
                Entity entity = EntityFromPhysicsKey(ActiveScene(), event.entity_a);
                return entity.valid() ? static_cast<UInt64>(entity.uuid()) : 0;
            })
            .def_property_readonly("uuid_b", [](const Collision2DEvent& event) -> UInt64 {
                Entity entity = EntityFromPhysicsKey(ActiveScene(), event.entity_b);
                return entity.valid() ? static_cast<UInt64>(entity.uuid()) : 0;
            })
            .def_property_readonly("point", [](const Collision2DEvent& event) { return event.point; })
            .def_property_readonly("normal", [](const Collision2DEvent& event) { return event.normal; })
            .def_property_readonly("relative_speed", [](const Collision2DEvent& event) { return event.relative_speed; })
            .def_property_readonly("is_sensor", [](const Collision2DEvent& event) { return event.is_sensor; })
            .def_property_readonly("phase", [](const Collision2DEvent& event) { return event.phase; });

        py::class_<ColliderDistance2D>(m, "ColliderDistance2D")
            .def_property_readonly("point_a", [](const ColliderDistance2D& value) { return value.point_a; })
            .def_property_readonly("point_b", [](const ColliderDistance2D& value) { return value.point_b; })
            .def_property_readonly("normal", [](const ColliderDistance2D& value) { return value.normal; })
            .def_property_readonly("distance", [](const ColliderDistance2D& value) { return value.distance; })
            .def_property_readonly("is_valid", [](const ColliderDistance2D& value) { return value.is_valid; })
            .def_property_readonly("is_overlapped", &ColliderDistance2D::is_overlapped);

        py::module_ physics = m.def_submodule("Physics2D");
        physics.def("raycast", [](const Vector2f& origin, const Vector2f& direction, float distance, UInt32 layer_mask) {
            return FirstHitToPython(RunRaycast(origin, direction, distance, layer_mask));
        }, py::arg("origin"), py::arg("direction"), py::arg("max_distance"),
           py::arg("layer_mask") = static_cast<UInt32>(0xFFFFFFFFu));
        physics.def("raycast_all", [](const Vector2f& origin, const Vector2f& direction, float distance, UInt32 layer_mask) {
            return HitsToPython(RunRaycast(origin, direction, distance, layer_mask));
        }, py::arg("origin"), py::arg("direction"), py::arg("max_distance"),
           py::arg("layer_mask") = static_cast<UInt32>(0xFFFFFFFFu));
        physics.def("box_cast", [](const Vector2f& center, const Vector2f& size, float angle,
                                   const Vector2f& direction, float distance, UInt32 layer_mask) {
            return FirstHitToPython(RunBoxCast(center, size, angle, direction, distance, layer_mask));
        }, py::arg("center"), py::arg("size"), py::arg("angle"), py::arg("direction"),
           py::arg("max_distance"), py::arg("layer_mask") = static_cast<UInt32>(0xFFFFFFFFu));
        physics.def("box_cast_all", [](const Vector2f& center, const Vector2f& size, float angle,
                                       const Vector2f& direction, float distance, UInt32 layer_mask) {
            return HitsToPython(RunBoxCast(center, size, angle, direction, distance, layer_mask));
        }, py::arg("center"), py::arg("size"), py::arg("angle"), py::arg("direction"),
           py::arg("max_distance"), py::arg("layer_mask") = static_cast<UInt32>(0xFFFFFFFFu));
        physics.def("overlap_aabb", [](const Vector2f& center, const Vector2f& half_size, UInt32 layer_mask) {
            DynamicArray<UInt32> entities;
            Scene* scene = ActiveScene();
            Physics2DRunSystem* physics_system = ActivePhysics2D();
            if (scene && physics_system) {
                physics_system->overlapAABB(scene->registry(), center, half_size,
                                            Query2DFilter{1u, layer_mask}, entities);
            }
            return EntitiesToPython(entities);
        }, py::arg("center"), py::arg("half_size"),
           py::arg("layer_mask") = static_cast<UInt32>(0xFFFFFFFFu));
        physics.def("ignore_collision", [](Entity a, Entity b, Bool ignore) {
            Scene* scene = ActiveScene();
            Physics2DRunSystem* physics_system = ActivePhysics2D();
            if (scene && physics_system && a.valid() && b.valid()) {
                physics_system->ignoreCollision(scene->registry(), a, b, ignore);
            }
        }, py::arg("a"), py::arg("b"), py::arg("ignore") = true);
        physics.def("get_collider_contacts", [](Entity entity) {
            DynamicArray<UInt32> entities;
            Scene* scene = ActiveScene();
            Physics2DRunSystem* physics_system = ActivePhysics2D();
            if (scene && physics_system && entity.valid()) {
                physics_system->getColliderContacts(scene->registry(), entity, entities);
            }
            return EntitiesToPython(entities);
        });
        physics.def("collider_distance", [](Entity a, Entity b) {
            ColliderDistance2D result;
            Scene* scene = ActiveScene();
            Physics2DRunSystem* physics_system = ActivePhysics2D();
            if (!scene || !physics_system || !a.valid() || !b.valid()) return result;
            float distance = 0.0f;
            const bool ok = physics_system->colliderDistance(scene->registry(), a, b, distance);
            const Vector2f ca = physics_system->getBodyPosition(scene->registry(), a);
            const Vector2f cb = physics_system->getBodyPosition(scene->registry(), b);
            const Vector2f diff = ca - cb;
            const float len = std::sqrt(diff.x * diff.x + diff.y * diff.y);
            result.point_a = ca;
            result.point_b = cb;
            result.normal = len > 1e-6f ? diff / len : Vector2f(0.0f, 1.0f);
            result.distance = ok ? distance : len;
            result.is_valid = true;
            return result;
        });
        physics.def("poll_events", []() {
            py::list result;
            Scene* scene = ActiveScene();
            Physics2DRunSystem* physics_system = ActivePhysics2D();
            if (!scene || !physics_system) return result;
            DynamicArray<Collision2DEvent> events;
            physics_system->takeCollisionEvents(scene->registry(), events);
            for (const Collision2DEvent& event : events) result.append(py::cast(event));
            return result;
        });
    }

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
