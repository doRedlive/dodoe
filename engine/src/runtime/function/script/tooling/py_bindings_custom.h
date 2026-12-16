// do@Redlive

#pragma once

#include "py_bindings.h"

#ifdef DODOE_PYTHON_ENABLED

#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/audio/audio_clip.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/render/pixel2d/sprite.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/function/world/components/animator_component.h"
#include "runtime/function/world/components/audio_source_component.h"
#include "runtime/function/world/components/foliage_renderer_component.h"
#include "runtime/function/world/components/hierarchy_component.h"
#include "runtime/function/world/components/joint2d_component.h"
#include "runtime/function/world/components/mesh_renderer_component.h"
#include "runtime/function/world/components/prefab_instance_component.h"
#include "runtime/function/world/components/rigidbody2d_component.h"
#include "runtime/function/world/components/rigidbody_component.h"
#include "runtime/function/world/components/sky_light_component.h"
#include "runtime/function/world/components/sprite_renderer_component.h"
#include "runtime/function/world/components/tilemap/tile_layer_component.h"
#include "runtime/function/world/prefab.h"

namespace dodoe::py_bindings {

    template <typename T>
    void CustomizeComponentBinding(py::class_<T>&) {}

    template <typename Owner, typename Target>
    inline void BindPPtrProperty(py::class_<Owner>& cls, const char* name, PPtr<Target> Owner::* member) {
        cls.def_property(name,
            [member](const Owner& owner) -> py::object {
                Target* object = (owner.*member).get();
                if (!object) return py::none();
                return py::cast(object, py::return_value_policy::reference);
            },
            [member](Owner& owner, py::object value) {
                if (value.is_none()) {
                    owner.*member = {};
                    return;
                }
                Target* object = value.cast<Target*>();
                owner.*member = object ? PPtr<Target>(object) : PPtr<Target>{};
            });
    }

    template <typename Owner>
    inline void BindUuidProperty(py::class_<Owner>& cls, const char* name, UUID Owner::* member) {
        cls.def_property(name,
            [member](const Owner& owner) { return static_cast<UInt64>(owner.*member); },
            [member](Owner& owner, UInt64 value) { owner.*member = UUID(value); });
    }

    inline void CustomizeComponentBinding(py::class_<Rigidbody2DComponent>& cls) {
        cls.def_readwrite("type", &Rigidbody2DComponent::type);
    }

    inline void CustomizeComponentBinding(py::class_<RigidbodyComponent>& cls) {
        cls.def_readwrite("type", &RigidbodyComponent::type);
    }

    inline void CustomizeComponentBinding(py::class_<AnimatorComponent>& cls) {
        BindPPtrProperty(cls, "controller", &AnimatorComponent::controller);
        cls.def("play", [](AnimatorComponent& self, const String& state_name) { self.play_request = state_name; })
            .def("stop", [](AnimatorComponent& self) { self.stop_requested = true; })
            .def("resume", [](AnimatorComponent& self) { self.resume_requested = true; })
            .def("set_float", [](AnimatorComponent& self, const String& name, const Float value) { self.parameters[name] = value; })
            .def("set_int", [](AnimatorComponent& self, const String& name, const Int32 value) { self.parameters[name] = static_cast<Float>(value); })
            .def("set_bool", [](AnimatorComponent& self, const String& name, const Bool value) { self.parameters[name] = value ? 1.0f : 0.0f; })
            .def("set_trigger", [](AnimatorComponent& self, const String& name) { self.parameters[name] = 1.0f; })
            .def("reset_trigger", [](AnimatorComponent& self, const String& name) { self.parameters[name] = 0.0f; })
            .def("get_float", [](const AnimatorComponent& self, const String& name) { const auto it = self.parameters.find(name); return it != self.parameters.end() ? it->second : 0.0f; })
            .def("get_int", [](const AnimatorComponent& self, const String& name) { const auto it = self.parameters.find(name); return it != self.parameters.end() ? static_cast<Int32>(it->second) : 0; })
            .def("get_bool", [](const AnimatorComponent& self, const String& name) { const auto it = self.parameters.find(name); return it != self.parameters.end() && it->second != 0.0f; });
    }

    inline void CustomizeComponentBinding(py::class_<AudioSourceComponent>& cls) {
        BindPPtrProperty(cls, "clip", &AudioSourceComponent::clip);
        cls.def("play", &AudioSourceComponent::play)
            .def("stop", &AudioSourceComponent::stop)
            .def("pause", &AudioSourceComponent::pause)
            .def("unpause", &AudioSourceComponent::unPause)
            .def_property_readonly("is_playing", &AudioSourceComponent::isPlaying);
    }

    inline void CustomizeComponentBinding(py::class_<SpriteRendererComponent>& cls) {
        BindPPtrProperty(cls, "sprite", &SpriteRendererComponent::sprite);
    }

    inline void CustomizeComponentBinding(py::class_<MeshRendererComponent>& cls) {
        BindPPtrProperty(cls, "mesh", &MeshRendererComponent::mesh);
    }

    inline void CustomizeComponentBinding(py::class_<FoliageRendererComponent>& cls) {
        BindPPtrProperty(cls, "mesh", &FoliageRendererComponent::mesh);
    }

    inline void CustomizeComponentBinding(py::class_<SkyLightComponent>& cls) {
        BindPPtrProperty(cls, "cubemap", &SkyLightComponent::cubemap);
    }

    inline void CustomizeComponentBinding(py::class_<PrefabInstanceComponent>& cls) {
        BindPPtrProperty(cls, "prefab", &PrefabInstanceComponent::prefab);
    }

    inline void CustomizeComponentBinding(py::class_<HierarchyComponent>& cls) {
        BindUuidProperty(cls, "parent_uuid", &HierarchyComponent::parent_uuid);
    }

    template <typename JointT>
    inline void BindJointTarget(py::class_<JointT>& cls) {
        BindUuidProperty(cls, "target_entity", &JointT::target_entity);
    }

    inline void CustomizeComponentBinding(py::class_<DistanceJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<FixedJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<RevoluteJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<SliderJoint2DComponent>& cls) { BindJointTarget(cls); }
    inline void CustomizeComponentBinding(py::class_<WheelJoint2DComponent>& cls) { BindJointTarget(cls); }

    inline void CustomizeComponentBinding(py::class_<TileLayerComponent>& cls) {
        cls.def("get_tile", &TileLayerComponent::getTile)
            .def("set_tile", &TileLayerComponent::setTile)
            .def("resize", &TileLayerComponent::resize)
            .def_property("tiles",
                [](const TileLayerComponent& self) {
                    py::list result;
                    for (UInt32 tile : self.tiles) result.append(tile);
                    return result;
                },
                [](TileLayerComponent& self, py::iterable values) {
                    self.tiles.clear();
                    for (py::handle value : values) self.tiles.push_back(py::cast<UInt32>(value));
                });
    }

}

#endif // DODOE_PYTHON_ENABLED
