#ifdef DODOE_PYTHON_ENABLED

#include "runtime/function/script/tooling/py_bindings.h"

#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/script/tooling/py_bindings_custom.h"

namespace dodoe::py_bindings {

void RegisterGeneratedComponents(py::module_& m) {
    {
    py::class_<AnimationDriveModeComponent> cls(m, "AnimationDriveModeComponent");
    cls.def(py::init<>())

        .def_readwrite("enabled", &AnimationDriveModeComponent::enabled)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<AnimationDriveModeComponent>("AnimationDriveModeComponent");
    }
    {
    py::class_<AnimatorComponent> cls(m, "AnimatorComponent");
    cls.def(py::init<>())


        .def_readwrite("speed", &AnimatorComponent::speed)

        .def_readwrite("play_on_awake", &AnimatorComponent::play_on_awake)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<AnimatorComponent>("AnimatorComponent");
    }
    {
    py::class_<AudioSourceComponent> cls(m, "AudioSourceComponent");
    cls.def(py::init<>())


        .def_readwrite("volume", &AudioSourceComponent::volume)

        .def_readwrite("pitch", &AudioSourceComponent::pitch)

        .def_readwrite("loop", &AudioSourceComponent::loop)

        .def_readwrite("play_on_awake", &AudioSourceComponent::play_on_awake)

        .def_readwrite("spatial_blend", &AudioSourceComponent::spatial_blend)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<AudioSourceComponent>("AudioSourceComponent");
    }
    {
    py::class_<BoneAttachmentComponent> cls(m, "BoneAttachmentComponent");
    cls.def(py::init<>())

        .def_readwrite("bone_name", &BoneAttachmentComponent::bone_name)

        .def_readwrite("local_offset", &BoneAttachmentComponent::local_offset)

        .def_readwrite("follow_rotation", &BoneAttachmentComponent::follow_rotation)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<BoneAttachmentComponent>("BoneAttachmentComponent");
    }
    {
    py::class_<BoxColliderComponent> cls(m, "BoxColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &BoxColliderComponent::offset)

        .def_readwrite("rotation", &BoxColliderComponent::rotation)

        .def_readwrite("size", &BoxColliderComponent::size)

        .def_readwrite("is_sensor", &BoxColliderComponent::is_sensor)

        .def_readwrite("layer", &BoxColliderComponent::layer)

        .def_readwrite("mask", &BoxColliderComponent::mask)

        .def_readwrite("density", &BoxColliderComponent::density)

        .def_readwrite("friction", &BoxColliderComponent::friction)

        .def_readwrite("restitution", &BoxColliderComponent::restitution)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<BoxColliderComponent>("BoxColliderComponent");
    }
    {
    py::class_<CameraComponent> cls(m, "CameraComponent");
    cls.def(py::init<>())

        .def_readwrite("zoom", &CameraComponent::zoom)

        .def_readwrite("fov", &CameraComponent::fov)

        .def_readwrite("near_plane", &CameraComponent::near_plane)

        .def_readwrite("far_plane", &CameraComponent::far_plane)

        .def_readwrite("aspect_ratio", &CameraComponent::aspect_ratio)

        .def_readwrite("background", &CameraComponent::background)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<CameraComponent>("CameraComponent");
    }
    {
    py::class_<CapsuleColliderComponent> cls(m, "CapsuleColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CapsuleColliderComponent::offset)

        .def_readwrite("rotation", &CapsuleColliderComponent::rotation)

        .def_readwrite("radius", &CapsuleColliderComponent::radius)

        .def_readwrite("half_height", &CapsuleColliderComponent::half_height)

        .def_readwrite("is_sensor", &CapsuleColliderComponent::is_sensor)

        .def_readwrite("layer", &CapsuleColliderComponent::layer)

        .def_readwrite("mask", &CapsuleColliderComponent::mask)

        .def_readwrite("density", &CapsuleColliderComponent::density)

        .def_readwrite("friction", &CapsuleColliderComponent::friction)

        .def_readwrite("restitution", &CapsuleColliderComponent::restitution)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<CapsuleColliderComponent>("CapsuleColliderComponent");
    }
    {
    py::class_<CircleRendererComponent> cls(m, "CircleRendererComponent");
    cls.def(py::init<>())

        .def_readwrite("radius", &CircleRendererComponent::radius)

        .def_readwrite("color", &CircleRendererComponent::color)

        .def_readwrite("segments", &CircleRendererComponent::segments)

        .def_readwrite("thickness", &CircleRendererComponent::thickness)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<CircleRendererComponent>("CircleRendererComponent");
    }
    {
    py::class_<BoxCollider2DComponent> cls(m, "BoxCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &BoxCollider2DComponent::offset)

        .def_readwrite("size", &BoxCollider2DComponent::size)

        .def_readwrite("is_sensor", &BoxCollider2DComponent::is_sensor)

        .def_readwrite("layer", &BoxCollider2DComponent::layer)

        .def_readwrite("mask", &BoxCollider2DComponent::mask)

        .def_readwrite("density", &BoxCollider2DComponent::density)

        .def_readwrite("friction", &BoxCollider2DComponent::friction)

        .def_readwrite("restitution", &BoxCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &BoxCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<BoxCollider2DComponent>("BoxCollider2DComponent");
    }
    {
    py::class_<CircleCollider2DComponent> cls(m, "CircleCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CircleCollider2DComponent::offset)

        .def_readwrite("radius", &CircleCollider2DComponent::radius)

        .def_readwrite("is_sensor", &CircleCollider2DComponent::is_sensor)

        .def_readwrite("layer", &CircleCollider2DComponent::layer)

        .def_readwrite("mask", &CircleCollider2DComponent::mask)

        .def_readwrite("density", &CircleCollider2DComponent::density)

        .def_readwrite("friction", &CircleCollider2DComponent::friction)

        .def_readwrite("restitution", &CircleCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &CircleCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<CircleCollider2DComponent>("CircleCollider2DComponent");
    }
    {
    py::class_<CapsuleCollider2DComponent> cls(m, "CapsuleCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &CapsuleCollider2DComponent::offset)

        .def_readwrite("size", &CapsuleCollider2DComponent::size)

        .def_readwrite("radius", &CapsuleCollider2DComponent::radius)

        .def_readwrite("is_sensor", &CapsuleCollider2DComponent::is_sensor)

        .def_readwrite("layer", &CapsuleCollider2DComponent::layer)

        .def_readwrite("mask", &CapsuleCollider2DComponent::mask)

        .def_readwrite("density", &CapsuleCollider2DComponent::density)

        .def_readwrite("friction", &CapsuleCollider2DComponent::friction)

        .def_readwrite("restitution", &CapsuleCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &CapsuleCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<CapsuleCollider2DComponent>("CapsuleCollider2DComponent");
    }
    {
    py::class_<EdgeCollider2DComponent> cls(m, "EdgeCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &EdgeCollider2DComponent::offset)

        .def_readwrite("is_sensor", &EdgeCollider2DComponent::is_sensor)

        .def_readwrite("layer", &EdgeCollider2DComponent::layer)

        .def_readwrite("mask", &EdgeCollider2DComponent::mask)

        .def_readwrite("friction", &EdgeCollider2DComponent::friction)

        .def_readwrite("restitution", &EdgeCollider2DComponent::restitution)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<EdgeCollider2DComponent>("EdgeCollider2DComponent");
    }
    {
    py::class_<PolygonCollider2DComponent> cls(m, "PolygonCollider2DComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &PolygonCollider2DComponent::offset)

        .def_readwrite("is_sensor", &PolygonCollider2DComponent::is_sensor)

        .def_readwrite("layer", &PolygonCollider2DComponent::layer)

        .def_readwrite("mask", &PolygonCollider2DComponent::mask)

        .def_readwrite("density", &PolygonCollider2DComponent::density)

        .def_readwrite("friction", &PolygonCollider2DComponent::friction)

        .def_readwrite("restitution", &PolygonCollider2DComponent::restitution)

        .def_readwrite("restitution_threshold", &PolygonCollider2DComponent::restitution_threshold)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<PolygonCollider2DComponent>("PolygonCollider2DComponent");
    }
    {
    py::class_<DecalRendererComponent> cls(m, "DecalRendererComponent");
    cls.def(py::init<>())


        .def_readwrite("tint", &DecalRendererComponent::tint)

        .def_readwrite("opacity", &DecalRendererComponent::opacity)

        .def_readwrite("projection_depth", &DecalRendererComponent::projection_depth)

        .def_readwrite("normal_fade", &DecalRendererComponent::normal_fade)

        .def_readwrite("edge_fade", &DecalRendererComponent::edge_fade)

        .def_readwrite("enabled", &DecalRendererComponent::enabled)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<DecalRendererComponent>("DecalRendererComponent");
    }
    {
    py::class_<FoliageRendererInstance> cls(m, "FoliageRendererInstance");
    cls.def(py::init<>())

        .def_readwrite("position", &FoliageRendererInstance::position)

        .def_readwrite("rotation", &FoliageRendererInstance::rotation)

        .def_readwrite("scale", &FoliageRendererInstance::scale)

        .def_readwrite("color_tint", &FoliageRendererInstance::color_tint)

        .def_readwrite("wind_phase", &FoliageRendererInstance::wind_phase)

        .def_readwrite("variation", &FoliageRendererInstance::variation)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<FoliageRendererInstance>("FoliageRendererInstance");
    }
    {
    py::class_<FoliageRendererComponent> cls(m, "FoliageRendererComponent");
    cls.def(py::init<>())


        .def_readwrite("visible", &FoliageRendererComponent::visible)

        .def_readwrite("cast_shadow", &FoliageRendererComponent::cast_shadow)

        .def_readwrite("instance_bounds_extent", &FoliageRendererComponent::instance_bounds_extent)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<FoliageRendererComponent>("FoliageRendererComponent");
    }
    {
    py::class_<HierarchyComponent> cls(m, "HierarchyComponent");
    cls.def(py::init<>())


        .def_readwrite("child_count", &HierarchyComponent::child_count)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<HierarchyComponent>("HierarchyComponent");
    }
    {
    py::class_<DistanceJoint2DComponent> cls(m, "DistanceJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &DistanceJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &DistanceJoint2DComponent::local_anchor_b)

        .def_readwrite("length", &DistanceJoint2DComponent::length)

        .def_readwrite("frequency", &DistanceJoint2DComponent::frequency)

        .def_readwrite("damping_ratio", &DistanceJoint2DComponent::damping_ratio)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<DistanceJoint2DComponent>("DistanceJoint2DComponent");
    }
    {
    py::class_<FixedJoint2DComponent> cls(m, "FixedJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &FixedJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &FixedJoint2DComponent::local_anchor_b)

        .def_readwrite("frequency", &FixedJoint2DComponent::frequency)

        .def_readwrite("damping_ratio", &FixedJoint2DComponent::damping_ratio)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<FixedJoint2DComponent>("FixedJoint2DComponent");
    }
    {
    py::class_<RevoluteJoint2DComponent> cls(m, "RevoluteJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &RevoluteJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &RevoluteJoint2DComponent::local_anchor_b)

        .def_readwrite("enable_limit", &RevoluteJoint2DComponent::enable_limit)

        .def_readwrite("lower_angle", &RevoluteJoint2DComponent::lower_angle)

        .def_readwrite("upper_angle", &RevoluteJoint2DComponent::upper_angle)

        .def_readwrite("enable_motor", &RevoluteJoint2DComponent::enable_motor)

        .def_readwrite("motor_speed", &RevoluteJoint2DComponent::motor_speed)

        .def_readwrite("max_motor_torque", &RevoluteJoint2DComponent::max_motor_torque)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<RevoluteJoint2DComponent>("RevoluteJoint2DComponent");
    }
    {
    py::class_<SliderJoint2DComponent> cls(m, "SliderJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &SliderJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &SliderJoint2DComponent::local_anchor_b)

        .def_readwrite("axis", &SliderJoint2DComponent::axis)

        .def_readwrite("enable_limit", &SliderJoint2DComponent::enable_limit)

        .def_readwrite("lower_translation", &SliderJoint2DComponent::lower_translation)

        .def_readwrite("upper_translation", &SliderJoint2DComponent::upper_translation)

        .def_readwrite("enable_motor", &SliderJoint2DComponent::enable_motor)

        .def_readwrite("motor_speed", &SliderJoint2DComponent::motor_speed)

        .def_readwrite("max_motor_force", &SliderJoint2DComponent::max_motor_force)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<SliderJoint2DComponent>("SliderJoint2DComponent");
    }
    {
    py::class_<WheelJoint2DComponent> cls(m, "WheelJoint2DComponent");
    cls.def(py::init<>())


        .def_readwrite("local_anchor_a", &WheelJoint2DComponent::local_anchor_a)

        .def_readwrite("local_anchor_b", &WheelJoint2DComponent::local_anchor_b)

        .def_readwrite("axis", &WheelJoint2DComponent::axis)

        .def_readwrite("frequency", &WheelJoint2DComponent::frequency)

        .def_readwrite("damping_ratio", &WheelJoint2DComponent::damping_ratio)

        .def_readwrite("enable_limit", &WheelJoint2DComponent::enable_limit)

        .def_readwrite("lower_translation", &WheelJoint2DComponent::lower_translation)

        .def_readwrite("upper_translation", &WheelJoint2DComponent::upper_translation)

        .def_readwrite("enable_motor", &WheelJoint2DComponent::enable_motor)

        .def_readwrite("motor_speed", &WheelJoint2DComponent::motor_speed)

        .def_readwrite("max_motor_torque", &WheelJoint2DComponent::max_motor_torque)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<WheelJoint2DComponent>("WheelJoint2DComponent");
    }
    {
    py::class_<DirectionalLightComponent> cls(m, "DirectionalLightComponent");
    cls.def(py::init<>())

        .def_readwrite("color", &DirectionalLightComponent::color)

        .def_readwrite("intensity", &DirectionalLightComponent::intensity)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<DirectionalLightComponent>("DirectionalLightComponent");
    }
    {
    py::class_<PointLightComponent> cls(m, "PointLightComponent");
    cls.def(py::init<>())

        .def_readwrite("color", &PointLightComponent::color)

        .def_readwrite("intensity", &PointLightComponent::intensity)

        .def_readwrite("radius", &PointLightComponent::radius)

        .def_readwrite("range", &PointLightComponent::range)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<PointLightComponent>("PointLightComponent");
    }
    {
    py::class_<SpotLightComponent> cls(m, "SpotLightComponent");
    cls.def(py::init<>())

        .def_readwrite("color", &SpotLightComponent::color)

        .def_readwrite("intensity", &SpotLightComponent::intensity)

        .def_readwrite("radius", &SpotLightComponent::radius)

        .def_readwrite("range", &SpotLightComponent::range)

        .def_readwrite("inner_angle", &SpotLightComponent::inner_angle)

        .def_readwrite("outer_angle", &SpotLightComponent::outer_angle)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<SpotLightComponent>("SpotLightComponent");
    }
    {
    py::class_<LineRendererComponent> cls(m, "LineRendererComponent");
    cls.def(py::init<>())

        .def_readwrite("direction", &LineRendererComponent::direction)

        .def_readwrite("length", &LineRendererComponent::length)

        .def_readwrite("thickness", &LineRendererComponent::thickness)

        .def_readwrite("color", &LineRendererComponent::color)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<LineRendererComponent>("LineRendererComponent");
    }
    {
    py::class_<MeshRendererComponent> cls(m, "MeshRendererComponent");
    cls.def(py::init<>())


        .def_readwrite("section_index", &MeshRendererComponent::section_index)

        .def_readwrite("visible", &MeshRendererComponent::visible)

        .def_readwrite("cast_shadow", &MeshRendererComponent::cast_shadow)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<MeshRendererComponent>("MeshRendererComponent");
    }
    {
    py::class_<PrefabInstanceComponent> cls(m, "PrefabInstanceComponent");
    cls.def(py::init<>())


        .def_readwrite("position", &PrefabInstanceComponent::position)

        .def_readwrite("rotation", &PrefabInstanceComponent::rotation)

        .def_readwrite("scale", &PrefabInstanceComponent::scale)

        .def_readwrite("overrides", &PrefabInstanceComponent::overrides)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<PrefabInstanceComponent>("PrefabInstanceComponent");
    }
    {
    py::class_<RectRendererComponent> cls(m, "RectRendererComponent");
    cls.def(py::init<>())

        .def_readwrite("size", &RectRendererComponent::size)

        .def_readwrite("color", &RectRendererComponent::color)

        .def_readwrite("thickness", &RectRendererComponent::thickness)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<RectRendererComponent>("RectRendererComponent");
    }
    {
    py::class_<Rigidbody2DComponent> cls(m, "Rigidbody2DComponent");
    cls.def(py::init<>())

        .def_readwrite("gravity_scale", &Rigidbody2DComponent::gravity_scale)

        .def_readwrite("linear_drag", &Rigidbody2DComponent::linear_drag)

        .def_readwrite("angular_drag", &Rigidbody2DComponent::angular_drag)

        .def_readwrite("fixed_rotation", &Rigidbody2DComponent::fixed_rotation)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<Rigidbody2DComponent>("Rigidbody2DComponent");
    }
    {
    py::class_<RigidbodyComponent> cls(m, "RigidbodyComponent");
    cls.def(py::init<>())

        .def_readwrite("gravity_scale", &RigidbodyComponent::gravity_scale)

        .def_readwrite("linear_damping", &RigidbodyComponent::linear_damping)

        .def_readwrite("angular_damping", &RigidbodyComponent::angular_damping)

        .def_readwrite("mass_override", &RigidbodyComponent::mass_override)

        .def_readwrite("lock_rotation", &RigidbodyComponent::lock_rotation)

        .def_readwrite("is_bullet", &RigidbodyComponent::is_bullet)

        .def_readwrite("enabled", &RigidbodyComponent::enabled)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<RigidbodyComponent>("RigidbodyComponent");
    }
    {
    py::class_<SkyLightComponent> cls(m, "SkyLightComponent");
    cls.def(py::init<>())


        .def_readwrite("intensity", &SkyLightComponent::intensity)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<SkyLightComponent>("SkyLightComponent");
    }
    {
    py::class_<SphereColliderComponent> cls(m, "SphereColliderComponent");
    cls.def(py::init<>())

        .def_readwrite("offset", &SphereColliderComponent::offset)

        .def_readwrite("rotation", &SphereColliderComponent::rotation)

        .def_readwrite("radius", &SphereColliderComponent::radius)

        .def_readwrite("is_sensor", &SphereColliderComponent::is_sensor)

        .def_readwrite("layer", &SphereColliderComponent::layer)

        .def_readwrite("mask", &SphereColliderComponent::mask)

        .def_readwrite("density", &SphereColliderComponent::density)

        .def_readwrite("friction", &SphereColliderComponent::friction)

        .def_readwrite("restitution", &SphereColliderComponent::restitution)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<SphereColliderComponent>("SphereColliderComponent");
    }
    {
    py::class_<SpriteRendererComponent> cls(m, "SpriteRendererComponent");
    cls.def(py::init<>())


        .def_readwrite("flip", &SpriteRendererComponent::flip)

        .def_readwrite("pivot", &SpriteRendererComponent::pivot)

        .def_readwrite("depth", &SpriteRendererComponent::depth)

        .def_readwrite("color", &SpriteRendererComponent::color)

        .def_readwrite("sorting_layer", &SpriteRendererComponent::sorting_layer)

        .def_readwrite("order_in_layer", &SpriteRendererComponent::order_in_layer)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<SpriteRendererComponent>("SpriteRendererComponent");
    }
    {
    py::class_<TagComponent> cls(m, "TagComponent");
    cls.def(py::init<>())

        .def_readwrite("tag", &TagComponent::tag)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<TagComponent>("TagComponent");
    }
    {
    py::class_<TileLayerComponent> cls(m, "TileLayerComponent");
    cls.def(py::init<>())

        .def_readwrite("layer_name", &TileLayerComponent::layer_name)

        .def_readwrite("layer_width", &TileLayerComponent::layer_width)

        .def_readwrite("layer_height", &TileLayerComponent::layer_height)

        .def_readwrite("visible", &TileLayerComponent::visible)

        .def_readwrite("opacity", &TileLayerComponent::opacity)

        .def_readwrite("offset_x", &TileLayerComponent::offset_x)

        .def_readwrite("offset_y", &TileLayerComponent::offset_y)

        .def_readwrite("sorting_layer", &TileLayerComponent::sorting_layer)

        .def_readwrite("order_in_layer", &TileLayerComponent::order_in_layer)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<TileLayerComponent>("TileLayerComponent");
    }
    {
    py::class_<TilemapComponent> cls(m, "TilemapComponent");
    cls.def(py::init<>())

        .def_readwrite("map_width", &TilemapComponent::map_width)

        .def_readwrite("map_height", &TilemapComponent::map_height)

        .def_readwrite("tile_width", &TilemapComponent::tile_width)

        .def_readwrite("tile_height", &TilemapComponent::tile_height)

        .def_readwrite("pixels_per_unit", &TilemapComponent::pixels_per_unit)
        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<TilemapComponent>("TilemapComponent");
    }
    {
    py::class_<TransformComponent> cls(m, "TransformComponent");
    cls.def(py::init<>())
        .def_property("position", &TransformComponent::getPosition, &TransformComponent::setPosition)

        .def_property("rotation", &TransformComponent::getRotation, &TransformComponent::setRotation)

        .def_property("scale", &TransformComponent::getScale, &TransformComponent::setScale)

        ;

    CustomizeComponentBinding(cls);

    RegisterComponentType<TransformComponent>("TransformComponent");
    }
}

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED

