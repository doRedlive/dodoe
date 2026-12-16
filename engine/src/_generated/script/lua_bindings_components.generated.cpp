#if defined(DODOE_LUA_ENABLED)

#include "runtime/function/script/lua/lua_script_bindings.h"
#include "runtime/function/world/components.h"

namespace dodoe {

    void RegisterLuaGeneratedComponents(LuaScriptBindings& bindings, sol::state_view lua) {
        lua.new_usertype<Vector2i>("Vector2i", sol::constructors<Vector2i(), Vector2i(int, int)>(),
            "x", &Vector2i::x, "y", &Vector2i::y);
        lua.new_usertype<Vector2f>("Vector2", sol::constructors<Vector2f(), Vector2f(float, float)>(),
            "x", &Vector2f::x, "y", &Vector2f::y);
        lua.new_usertype<Vector3i>("Vector3i", sol::constructors<Vector3i(), Vector3i(int, int, int)>(),
            "x", &Vector3i::x, "y", &Vector3i::y, "z", &Vector3i::z);
        lua.new_usertype<Vector3f>("Vector3", sol::constructors<Vector3f(), Vector3f(float, float, float)>(),
            "x", &Vector3f::x, "y", &Vector3f::y, "z", &Vector3f::z);
        lua.new_usertype<Vector4i>("Vector4i", sol::constructors<Vector4i(), Vector4i(int, int, int, int)>(),
            "x", &Vector4i::x, "y", &Vector4i::y, "z", &Vector4i::z, "w", &Vector4i::w);
        lua.new_usertype<Vector4f>("Vector4", sol::constructors<Vector4f(), Vector4f(float, float, float, float)>(),
            "x", &Vector4f::x, "y", &Vector4f::y, "z", &Vector4f::z, "w", &Vector4f::w);
        lua.new_usertype<Color>("Color", sol::constructors<Color(), Color(float, float, float, float)>(),
            "r", &Color::r, "g", &Color::g, "b", &Color::b, "a", &Color::a);

        sol::table components = lua.create_table();
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<AnimationDriveModeComponent>;
            auto component_type = lua.new_usertype<ComponentView>("AnimationDriveModeComponent", sol::no_constructor);
            component_type["enabled"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enabled) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enabled = value; }
                });
            bindings.registerComponentType<AnimationDriveModeComponent>(components, "AnimationDriveModeComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<AnimatorComponent>;
            auto component_type = lua.new_usertype<ComponentView>("AnimatorComponent", sol::no_constructor);
            component_type["speed"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->speed) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->speed = value; }
                });
            component_type["play_on_awake"] = sol::property(
                [](ComponentView& view) -> Bool {
                    auto* component = view.get();
                    return component ? Bool(component->play_on_awake) : Bool{};
                },
                [](ComponentView& view, const Bool& value) {
                    if (auto* component = view.get()) { component->play_on_awake = value; }
                });
            bindings.registerComponentType<AnimatorComponent>(components, "AnimatorComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<AudioSourceComponent>;
            auto component_type = lua.new_usertype<ComponentView>("AudioSourceComponent", sol::no_constructor);
            component_type["volume"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->volume) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->setVolume(value); }
                });
            component_type["pitch"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->pitch) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->setPitch(value); }
                });
            component_type["loop"] = sol::property(
                [](ComponentView& view) -> Bool {
                    auto* component = view.get();
                    return component ? Bool(component->loop) : Bool{};
                },
                [](ComponentView& view, const Bool& value) {
                    if (auto* component = view.get()) { component->setLoop(value); }
                });
            component_type["play_on_awake"] = sol::property(
                [](ComponentView& view) -> Bool {
                    auto* component = view.get();
                    return component ? Bool(component->play_on_awake) : Bool{};
                },
                [](ComponentView& view, const Bool& value) {
                    if (auto* component = view.get()) { component->play_on_awake = value; }
                });
            component_type["spatial_blend"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->spatial_blend) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->setSpatialBlend(value); }
                });
            bindings.registerComponentType<AudioSourceComponent>(components, "AudioSourceComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<BoneAttachmentComponent>;
            auto component_type = lua.new_usertype<ComponentView>("BoneAttachmentComponent", sol::no_constructor);
            component_type["bone_name"] = sol::property(
                [](ComponentView& view) -> std::string {
                    auto* component = view.get();
                    return component ? std::string(component->bone_name) : std::string{};
                },
                [](ComponentView& view, const std::string& value) {
                    if (auto* component = view.get()) { component->bone_name = value; }
                });
            component_type["local_offset"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->local_offset) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->local_offset = value; }
                });
            component_type["follow_rotation"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->follow_rotation) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->follow_rotation = value; }
                });
            bindings.registerComponentType<BoneAttachmentComponent>(components, "BoneAttachmentComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<BoxColliderComponent>;
            auto component_type = lua.new_usertype<ComponentView>("BoxColliderComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->offset) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["rotation"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->rotation) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->rotation = value; }
                });
            component_type["size"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->size) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->size = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            bindings.registerComponentType<BoxColliderComponent>(components, "BoxColliderComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<CameraComponent>;
            auto component_type = lua.new_usertype<ComponentView>("CameraComponent", sol::no_constructor);
            component_type["zoom"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->zoom) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->setZoom(value); }
                });
            component_type["fov"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->fov) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->fov = value; }
                });
            component_type["near_plane"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->near_plane) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->near_plane = value; }
                });
            component_type["far_plane"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->far_plane) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->far_plane = value; }
                });
            component_type["aspect_ratio"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->aspect_ratio) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->aspect_ratio = value; }
                });
            component_type["background"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->background) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->background = value; }
                });
            bindings.registerComponentType<CameraComponent>(components, "CameraComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<CapsuleColliderComponent>;
            auto component_type = lua.new_usertype<ComponentView>("CapsuleColliderComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->offset) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["rotation"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->rotation) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->rotation = value; }
                });
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->radius) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["half_height"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->half_height) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->half_height = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            bindings.registerComponentType<CapsuleColliderComponent>(components, "CapsuleColliderComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<CircleRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("CircleRendererComponent", sol::no_constructor);
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->radius) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            component_type["segments"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->segments) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->segments = value; }
                });
            component_type["thickness"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->thickness) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->thickness = value; }
                });
            bindings.registerComponentType<CircleRendererComponent>(components, "CircleRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<BoxCollider2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("BoxCollider2DComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->offset) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["size"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->size) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->size = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            component_type["restitution_threshold"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution_threshold) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution_threshold = value; }
                });
            bindings.registerComponentType<BoxCollider2DComponent>(components, "BoxCollider2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<CircleCollider2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("CircleCollider2DComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->offset) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->radius) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            component_type["restitution_threshold"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution_threshold) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution_threshold = value; }
                });
            bindings.registerComponentType<CircleCollider2DComponent>(components, "CircleCollider2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<CapsuleCollider2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("CapsuleCollider2DComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->offset) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["size"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->size) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->size = value; }
                });
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->radius) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            component_type["restitution_threshold"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution_threshold) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution_threshold = value; }
                });
            bindings.registerComponentType<CapsuleCollider2DComponent>(components, "CapsuleCollider2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<EdgeCollider2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("EdgeCollider2DComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->offset) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            bindings.registerComponentType<EdgeCollider2DComponent>(components, "EdgeCollider2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<PolygonCollider2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("PolygonCollider2DComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->offset) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            component_type["restitution_threshold"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution_threshold) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution_threshold = value; }
                });
            bindings.registerComponentType<PolygonCollider2DComponent>(components, "PolygonCollider2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<DecalRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("DecalRendererComponent", sol::no_constructor);
            component_type["tint"] = sol::property(
                [](ComponentView& view) -> Vector4f {
                    auto* component = view.get();
                    return component ? Vector4f(component->tint) : Vector4f{};
                },
                [](ComponentView& view, const Vector4f& value) {
                    if (auto* component = view.get()) { component->tint = value; }
                });
            component_type["opacity"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->opacity) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->opacity = value; }
                });
            component_type["projection_depth"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->projection_depth) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->projection_depth = value; }
                });
            component_type["normal_fade"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->normal_fade) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->normal_fade = value; }
                });
            component_type["edge_fade"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->edge_fade) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->edge_fade = value; }
                });
            component_type["enabled"] = sol::property(
                [](ComponentView& view) -> Bool {
                    auto* component = view.get();
                    return component ? Bool(component->enabled) : Bool{};
                },
                [](ComponentView& view, const Bool& value) {
                    if (auto* component = view.get()) { component->enabled = value; }
                });
            bindings.registerComponentType<DecalRendererComponent>(components, "DecalRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<FoliageRendererInstance>;
            auto component_type = lua.new_usertype<ComponentView>("FoliageRendererInstance", sol::no_constructor);
            component_type["position"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->position) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->position = value; }
                });
            component_type["rotation"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->rotation) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->rotation = value; }
                });
            component_type["scale"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->scale) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->scale = value; }
                });
            component_type["color_tint"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color_tint) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color_tint = value; }
                });
            component_type["wind_phase"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->wind_phase) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->wind_phase = value; }
                });
            component_type["variation"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->variation) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->variation = value; }
                });
            bindings.registerComponentType<FoliageRendererInstance>(components, "FoliageRendererInstance");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<FoliageRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("FoliageRendererComponent", sol::no_constructor);
            component_type["visible"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->visible) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->visible = value; }
                });
            component_type["cast_shadow"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->cast_shadow) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->cast_shadow = value; }
                });
            component_type["instance_bounds_extent"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->instance_bounds_extent) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->instance_bounds_extent = value; }
                });
            bindings.registerComponentType<FoliageRendererComponent>(components, "FoliageRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<HierarchyComponent>;
            auto component_type = lua.new_usertype<ComponentView>("HierarchyComponent", sol::no_constructor);
            component_type["child_count"] = sol::property(
                [](ComponentView& view) -> int {
                    auto* component = view.get();
                    return component ? int(component->child_count) : int{};
                },
                [](ComponentView& view, const int& value) {
                    if (auto* component = view.get()) { component->child_count = value; }
                });
            bindings.registerComponentType<HierarchyComponent>(components, "HierarchyComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<DistanceJoint2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("DistanceJoint2DComponent", sol::no_constructor);
            component_type["local_anchor_a"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_a) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_a = value; }
                });
            component_type["local_anchor_b"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_b) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_b = value; }
                });
            component_type["length"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->length) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->length = value; }
                });
            component_type["frequency"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->frequency) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->frequency = value; }
                });
            component_type["damping_ratio"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->damping_ratio) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->damping_ratio = value; }
                });
            bindings.registerComponentType<DistanceJoint2DComponent>(components, "DistanceJoint2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<FixedJoint2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("FixedJoint2DComponent", sol::no_constructor);
            component_type["local_anchor_a"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_a) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_a = value; }
                });
            component_type["local_anchor_b"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_b) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_b = value; }
                });
            component_type["frequency"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->frequency) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->frequency = value; }
                });
            component_type["damping_ratio"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->damping_ratio) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->damping_ratio = value; }
                });
            bindings.registerComponentType<FixedJoint2DComponent>(components, "FixedJoint2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<RevoluteJoint2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("RevoluteJoint2DComponent", sol::no_constructor);
            component_type["local_anchor_a"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_a) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_a = value; }
                });
            component_type["local_anchor_b"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_b) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_b = value; }
                });
            component_type["enable_limit"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enable_limit) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enable_limit = value; }
                });
            component_type["lower_angle"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->lower_angle) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->lower_angle = value; }
                });
            component_type["upper_angle"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->upper_angle) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->upper_angle = value; }
                });
            component_type["enable_motor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enable_motor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enable_motor = value; }
                });
            component_type["motor_speed"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->motor_speed) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->motor_speed = value; }
                });
            component_type["max_motor_torque"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->max_motor_torque) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->max_motor_torque = value; }
                });
            bindings.registerComponentType<RevoluteJoint2DComponent>(components, "RevoluteJoint2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<SliderJoint2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("SliderJoint2DComponent", sol::no_constructor);
            component_type["local_anchor_a"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_a) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_a = value; }
                });
            component_type["local_anchor_b"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_b) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_b = value; }
                });
            component_type["axis"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->axis) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->axis = value; }
                });
            component_type["enable_limit"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enable_limit) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enable_limit = value; }
                });
            component_type["lower_translation"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->lower_translation) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->lower_translation = value; }
                });
            component_type["upper_translation"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->upper_translation) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->upper_translation = value; }
                });
            component_type["enable_motor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enable_motor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enable_motor = value; }
                });
            component_type["motor_speed"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->motor_speed) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->motor_speed = value; }
                });
            component_type["max_motor_force"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->max_motor_force) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->max_motor_force = value; }
                });
            bindings.registerComponentType<SliderJoint2DComponent>(components, "SliderJoint2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<WheelJoint2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("WheelJoint2DComponent", sol::no_constructor);
            component_type["local_anchor_a"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_a) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_a = value; }
                });
            component_type["local_anchor_b"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->local_anchor_b) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->local_anchor_b = value; }
                });
            component_type["axis"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->axis) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->axis = value; }
                });
            component_type["frequency"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->frequency) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->frequency = value; }
                });
            component_type["damping_ratio"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->damping_ratio) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->damping_ratio = value; }
                });
            component_type["enable_limit"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enable_limit) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enable_limit = value; }
                });
            component_type["lower_translation"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->lower_translation) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->lower_translation = value; }
                });
            component_type["upper_translation"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->upper_translation) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->upper_translation = value; }
                });
            component_type["enable_motor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enable_motor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enable_motor = value; }
                });
            component_type["motor_speed"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->motor_speed) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->motor_speed = value; }
                });
            component_type["max_motor_torque"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->max_motor_torque) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->max_motor_torque = value; }
                });
            bindings.registerComponentType<WheelJoint2DComponent>(components, "WheelJoint2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<DirectionalLightComponent>;
            auto component_type = lua.new_usertype<ComponentView>("DirectionalLightComponent", sol::no_constructor);
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            component_type["intensity"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->intensity) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->intensity = value; }
                });
            bindings.registerComponentType<DirectionalLightComponent>(components, "DirectionalLightComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<PointLightComponent>;
            auto component_type = lua.new_usertype<ComponentView>("PointLightComponent", sol::no_constructor);
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            component_type["intensity"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->intensity) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->intensity = value; }
                });
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->radius) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["range"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->range) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->range = value; }
                });
            bindings.registerComponentType<PointLightComponent>(components, "PointLightComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<SpotLightComponent>;
            auto component_type = lua.new_usertype<ComponentView>("SpotLightComponent", sol::no_constructor);
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            component_type["intensity"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->intensity) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->intensity = value; }
                });
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->radius) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["range"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->range) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->range = value; }
                });
            component_type["inner_angle"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->inner_angle) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->inner_angle = value; }
                });
            component_type["outer_angle"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->outer_angle) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->outer_angle = value; }
                });
            bindings.registerComponentType<SpotLightComponent>(components, "SpotLightComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<LineRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("LineRendererComponent", sol::no_constructor);
            component_type["direction"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->direction) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->direction = value; }
                });
            component_type["length"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->length) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->length = value; }
                });
            component_type["thickness"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->thickness) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->thickness = value; }
                });
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            bindings.registerComponentType<LineRendererComponent>(components, "LineRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<MeshRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("MeshRendererComponent", sol::no_constructor);
            component_type["section_index"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->section_index) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->section_index = value; }
                });
            component_type["visible"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->visible) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->visible = value; }
                });
            component_type["cast_shadow"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->cast_shadow) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->cast_shadow = value; }
                });
            bindings.registerComponentType<MeshRendererComponent>(components, "MeshRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<PrefabInstanceComponent>;
            auto component_type = lua.new_usertype<ComponentView>("PrefabInstanceComponent", sol::no_constructor);
            component_type["position"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->position) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->position = value; }
                });
            component_type["rotation"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->rotation) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->rotation = value; }
                });
            component_type["scale"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->scale) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->scale = value; }
                });
            component_type["overrides"] = sol::property(
                [](ComponentView& view) -> std::string {
                    auto* component = view.get();
                    return component ? std::string(component->overrides) : std::string{};
                },
                [](ComponentView& view, const std::string& value) {
                    if (auto* component = view.get()) { component->overrides = value; }
                });
            bindings.registerComponentType<PrefabInstanceComponent>(components, "PrefabInstanceComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<RectRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("RectRendererComponent", sol::no_constructor);
            component_type["size"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->size) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->size = value; }
                });
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            component_type["thickness"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->thickness) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->thickness = value; }
                });
            bindings.registerComponentType<RectRendererComponent>(components, "RectRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<Rigidbody2DComponent>;
            auto component_type = lua.new_usertype<ComponentView>("Rigidbody2DComponent", sol::no_constructor);
            component_type["gravity_scale"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->gravity_scale) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->gravity_scale = value; }
                });
            component_type["linear_drag"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->linear_drag) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->linear_drag = value; }
                });
            component_type["angular_drag"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->angular_drag) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->angular_drag = value; }
                });
            component_type["fixed_rotation"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->fixed_rotation) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->fixed_rotation = value; }
                });
            bindings.registerComponentType<Rigidbody2DComponent>(components, "Rigidbody2DComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<RigidbodyComponent>;
            auto component_type = lua.new_usertype<ComponentView>("RigidbodyComponent", sol::no_constructor);
            component_type["gravity_scale"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->gravity_scale) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->gravity_scale = value; }
                });
            component_type["linear_damping"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->linear_damping) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->linear_damping = value; }
                });
            component_type["angular_damping"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->angular_damping) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->angular_damping = value; }
                });
            component_type["mass_override"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->mass_override) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->mass_override = value; }
                });
            component_type["lock_rotation"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->lock_rotation) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->lock_rotation = value; }
                });
            component_type["is_bullet"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_bullet) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_bullet = value; }
                });
            component_type["enabled"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->enabled) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->enabled = value; }
                });
            bindings.registerComponentType<RigidbodyComponent>(components, "RigidbodyComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<SkyLightComponent>;
            auto component_type = lua.new_usertype<ComponentView>("SkyLightComponent", sol::no_constructor);
            component_type["intensity"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->intensity) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->intensity = value; }
                });
            bindings.registerComponentType<SkyLightComponent>(components, "SkyLightComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<SphereColliderComponent>;
            auto component_type = lua.new_usertype<ComponentView>("SphereColliderComponent", sol::no_constructor);
            component_type["offset"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->offset) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->offset = value; }
                });
            component_type["rotation"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->rotation) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->rotation = value; }
                });
            component_type["radius"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->radius) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->radius = value; }
                });
            component_type["is_sensor"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->is_sensor) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->is_sensor = value; }
                });
            component_type["layer"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->layer) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->layer = value; }
                });
            component_type["mask"] = sol::property(
                [](ComponentView& view) -> uint32_t {
                    auto* component = view.get();
                    return component ? uint32_t(component->mask) : uint32_t{};
                },
                [](ComponentView& view, const uint32_t& value) {
                    if (auto* component = view.get()) { component->mask = value; }
                });
            component_type["density"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->density) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->density = value; }
                });
            component_type["friction"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->friction) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->friction = value; }
                });
            component_type["restitution"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->restitution) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->restitution = value; }
                });
            bindings.registerComponentType<SphereColliderComponent>(components, "SphereColliderComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<SpriteRendererComponent>;
            auto component_type = lua.new_usertype<ComponentView>("SpriteRendererComponent", sol::no_constructor);
            component_type["flip"] = sol::property(
                [](ComponentView& view) -> bool {
                    auto* component = view.get();
                    return component ? bool(component->flip) : bool{};
                },
                [](ComponentView& view, const bool& value) {
                    if (auto* component = view.get()) { component->flip = value; }
                });
            component_type["pivot"] = sol::property(
                [](ComponentView& view) -> Vector2f {
                    auto* component = view.get();
                    return component ? Vector2f(component->pivot) : Vector2f{};
                },
                [](ComponentView& view, const Vector2f& value) {
                    if (auto* component = view.get()) { component->pivot = value; }
                });
            component_type["depth"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->depth) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->depth = value; }
                });
            component_type["color"] = sol::property(
                [](ComponentView& view) -> Color {
                    auto* component = view.get();
                    return component ? Color(component->color) : Color{};
                },
                [](ComponentView& view, const Color& value) {
                    if (auto* component = view.get()) { component->color = value; }
                });
            component_type["sorting_layer"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->sorting_layer) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->sorting_layer = value; }
                });
            component_type["order_in_layer"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->order_in_layer) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->order_in_layer = value; }
                });
            bindings.registerComponentType<SpriteRendererComponent>(components, "SpriteRendererComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<TagComponent>;
            auto component_type = lua.new_usertype<ComponentView>("TagComponent", sol::no_constructor);
            component_type["tag"] = sol::property(
                [](ComponentView& view) -> std::string {
                    auto* component = view.get();
                    return component ? std::string(component->getTag()) : std::string{};
                },
                [](ComponentView& view, const std::string& value) {
                    if (auto* component = view.get()) { component->setTag(value); }
                });
            bindings.registerComponentType<TagComponent>(components, "TagComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<TileLayerComponent>;
            auto component_type = lua.new_usertype<ComponentView>("TileLayerComponent", sol::no_constructor);
            component_type["layer_name"] = sol::property(
                [](ComponentView& view) -> std::string {
                    auto* component = view.get();
                    return component ? std::string(component->layer_name) : std::string{};
                },
                [](ComponentView& view, const std::string& value) {
                    if (auto* component = view.get()) { component->layer_name = value; }
                });
            component_type["layer_width"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->layer_width) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->layer_width = value; }
                });
            component_type["layer_height"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->layer_height) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->layer_height = value; }
                });
            component_type["visible"] = sol::property(
                [](ComponentView& view) -> Bool {
                    auto* component = view.get();
                    return component ? Bool(component->visible) : Bool{};
                },
                [](ComponentView& view, const Bool& value) {
                    if (auto* component = view.get()) { component->visible = value; }
                });
            component_type["opacity"] = sol::property(
                [](ComponentView& view) -> float {
                    auto* component = view.get();
                    return component ? float(component->opacity) : float{};
                },
                [](ComponentView& view, const float& value) {
                    if (auto* component = view.get()) { component->opacity = value; }
                });
            component_type["offset_x"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->offset_x) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->offset_x = value; }
                });
            component_type["offset_y"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->offset_y) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->offset_y = value; }
                });
            component_type["sorting_layer"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->sorting_layer) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->sorting_layer = value; }
                });
            component_type["order_in_layer"] = sol::property(
                [](ComponentView& view) -> Int32 {
                    auto* component = view.get();
                    return component ? Int32(component->order_in_layer) : Int32{};
                },
                [](ComponentView& view, const Int32& value) {
                    if (auto* component = view.get()) { component->order_in_layer = value; }
                });
            bindings.registerComponentType<TileLayerComponent>(components, "TileLayerComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<TilemapComponent>;
            auto component_type = lua.new_usertype<ComponentView>("TilemapComponent", sol::no_constructor);
            component_type["map_width"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->map_width) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->map_width = value; }
                });
            component_type["map_height"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->map_height) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->map_height = value; }
                });
            component_type["tile_width"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->tile_width) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->tile_width = value; }
                });
            component_type["tile_height"] = sol::property(
                [](ComponentView& view) -> UInt32 {
                    auto* component = view.get();
                    return component ? UInt32(component->tile_height) : UInt32{};
                },
                [](ComponentView& view, const UInt32& value) {
                    if (auto* component = view.get()) { component->tile_height = value; }
                });
            component_type["pixels_per_unit"] = sol::property(
                [](ComponentView& view) -> Float {
                    auto* component = view.get();
                    return component ? Float(component->getPixelsPerUnit()) : Float{};
                },
                [](ComponentView& view, const Float& value) {
                    if (auto* component = view.get()) { component->pixels_per_unit = value; }
                });
            bindings.registerComponentType<TilemapComponent>(components, "TilemapComponent");
        }
        {
            using ComponentView = LuaScriptBindings::ComponentInstance<TransformComponent>;
            auto component_type = lua.new_usertype<ComponentView>("TransformComponent", sol::no_constructor);
            component_type["position"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->getPosition()) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->setPosition(value); }
                });
            component_type["rotation"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->getRotation()) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->setRotation(value); }
                });
            component_type["scale"] = sol::property(
                [](ComponentView& view) -> Vector3f {
                    auto* component = view.get();
                    return component ? Vector3f(component->getScale()) : Vector3f{};
                },
                [](ComponentView& view, const Vector3f& value) {
                    if (auto* component = view.get()) { component->setScale(value); }
                });
            bindings.registerComponentType<TransformComponent>(components, "TransformComponent");
        }
        sol::table dodoe_api = lua["dodoe"];
        dodoe_api.set("components", components);
    }

} // namespace dodoe

#endif

