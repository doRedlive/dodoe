#pragma once

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/core/meta/serializer/serializer.h"

#include "runtime\function\world\components\decal_renderer_component.h"

namespace dodoe::TypeFieldReflectionOperator {

class TypeDecalRendererComponentOperator {
public:
    static const char* TypeName() { return "DecalRendererComponent"; }

    static int GetBaseClassReflectionInstanceList(dodoe::ReflectionInstance*& out_list, void* instance) {
        
        out_list = nullptr;
        return 0;
    }

    static void* ConstructorWithJson(const dodoe::Json& json_context) {
        auto* obj = new DecalRendererComponent();
        if (json_context.is_object()) {
            if (json_context.contains("texture")) {
                dodoe::Serializer::read(json_context.at("texture"), obj->texture);
            }
            if (json_context.contains("tint")) {
                dodoe::Serializer::read(json_context.at("tint"), obj->tint);
            }
            if (json_context.contains("opacity")) {
                dodoe::Serializer::read(json_context.at("opacity"), obj->opacity);
            }
            if (json_context.contains("projection_depth")) {
                dodoe::Serializer::read(json_context.at("projection_depth"), obj->projection_depth);
            }
            if (json_context.contains("normal_fade")) {
                dodoe::Serializer::read(json_context.at("normal_fade"), obj->normal_fade);
            }
            if (json_context.contains("edge_fade")) {
                dodoe::Serializer::read(json_context.at("edge_fade"), obj->edge_fade);
            }
            if (json_context.contains("enabled")) {
                dodoe::Serializer::read(json_context.at("enabled"), obj->enabled);
            }
        }
        return obj;
    }

    static dodoe::Json WriteJsonByName(void* instance) {
        auto* obj = static_cast<DecalRendererComponent*>(instance);
        dodoe::Json j = dodoe::Json::object();
        j["texture"] = dodoe::Serializer::write(obj->texture);
        j["tint"] = dodoe::Serializer::write(obj->tint);
        j["opacity"] = dodoe::Serializer::write(obj->opacity);
        j["projection_depth"] = dodoe::Serializer::write(obj->projection_depth);
        j["normal_fade"] = dodoe::Serializer::write(obj->normal_fade);
        j["edge_fade"] = dodoe::Serializer::write(obj->edge_fade);
        j["enabled"] = dodoe::Serializer::write(obj->enabled);
        return j;
    }

    static void Register() {
        dodoe::TypeMetaRegisterInterface::register2classmap(
            TypeName(),
            new dodoe::ClassFuncTuple(
                GetBaseClassReflectionInstanceList,
                ConstructorWithJson,
                WriteJsonByName
            )
        );

        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->texture)>>;
                    static_cast<DecalRendererComponent*>(instance)->texture = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->texture);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "texture"; },
                []() -> const char* { return "PPtr<Texture2D>"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Ptr; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->tint)>>;
                    static_cast<DecalRendererComponent*>(instance)->tint = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->tint);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "tint"; },
                []() -> const char* { return "Vector4f"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Vec4; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->opacity)>>;
                    static_cast<DecalRendererComponent*>(instance)->opacity = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->opacity);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "opacity"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->projection_depth)>>;
                    static_cast<DecalRendererComponent*>(instance)->projection_depth = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->projection_depth);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "projection_depth"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->normal_fade)>>;
                    static_cast<DecalRendererComponent*>(instance)->normal_fade = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->normal_fade);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "normal_fade"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->edge_fade)>>;
                    static_cast<DecalRendererComponent*>(instance)->edge_fade = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->edge_fade);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "edge_fade"; },
                []() -> const char* { return "Float"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::F32; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );
        dodoe::TypeMetaRegisterInterface::register2fieldmap(
            TypeName(),
            new dodoe::FieldFuncTuple(
                [](void* instance, void* value) {
                    using FieldType = std::remove_cv_t<std::remove_reference_t<decltype(static_cast<DecalRendererComponent*>(instance)->enabled)>>;
                    static_cast<DecalRendererComponent*>(instance)->enabled = *static_cast<FieldType*>(value);
                },
                [](void* instance) -> void* {
                    return &(static_cast<DecalRendererComponent*>(instance)->enabled);
                },
                []() -> const char* { return "DecalRendererComponent"; },
                []() -> const char* { return "enabled"; },
                []() -> const char* { return "Bool"; },
                []() -> bool { return false; },
                []() -> dodoe::FieldType { return dodoe::FieldType::Bool; },
                [](std::vector<std::pair<const char*, const char*>>& out) {
                    out.emplace_back("Enable", "");
                }
            )
        );

        

        
    }
};

inline void RegisterAllDecalRendererComponentReflection() {
    TypeDecalRendererComponentOperator::Register();

}

} // namespace dodoe::TypeFieldReflectionOperator


