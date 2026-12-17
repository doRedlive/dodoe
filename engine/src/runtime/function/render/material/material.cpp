// do@Redlive

#include "material.h"

#include "runtime/core/meta/serializer/serializer.h"
#include "runtime/core/utils/common.h"
#include "runtime/core/utils/json.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/resource/asset/types/material_asset.h"
#include "runtime/resource/resource_manager.h"

#include <fstream>
#include <sstream>

namespace dodoe {

    namespace {

        UnorderedMap<InstanceID, Scope<Material>> s_material_cache{};

    }

    Bool Material::loadFromJson(const String& absolute_path) {
        DO_PROFILE_SCOPE_CATEGORY("Material::loadFromJson", "asset");
        std::ifstream file(absolute_path.c_str());
        if (!file.is_open()) {
            DO_ERROR("Material::loadFromJson: failed to open '{}'", absolute_path);
            return false;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        Json json;
        try {
            json = Json::parse(buffer.str());
        } catch (const Json::exception& e) {
            DO_ERROR("Material::loadFromJson: JSON parse failed for '{}': {}", absolute_path, e.what());
            return false;
        }

        if (json.contains("color")) {
            Serializer::read(json["color"], m_color);
        }
        if (json.contains("emissive")) {
            Serializer::read(json["emissive"], m_emissive);
        }
        if (json.contains("metallic")) {
            Serializer::read(json["metallic"], m_metallic);
        }
        if (json.contains("roughness")) {
            Serializer::read(json["roughness"], m_roughness);
        }
        if (json.contains("base_color_texture")) {
            Serializer::read(json["base_color_texture"], m_base_color_texture);
        }
        if (json.contains("normal_texture")) {
            Serializer::read(json["normal_texture"], m_normal_texture);
        }
        if (json.contains("metallic_roughness_texture")) {
            Serializer::read(json["metallic_roughness_texture"], m_metallic_roughness_texture);
        }
        if (json.contains("emissive_texture")) {
            Serializer::read(json["emissive_texture"], m_emissive_texture);
        }

        // DO_DEBUG("Material: loaded '{}'", absolute_path);
        return true;
    }

    Bool Material::saveToJson(const String& absolute_path) const {
        DO_PROFILE_SCOPE_CATEGORY("Material::saveToJson", "asset");
        std::ofstream file(absolute_path.c_str());
        if (!file.is_open()) {
            DO_ERROR("Material::saveToJson: failed to open '{}'", absolute_path);
            return false;
        }

        Json json;
        json["color"] = Serializer::write(m_color);
        json["emissive"] = Serializer::write(m_emissive);
        json["metallic"] = Serializer::write(m_metallic);
        json["roughness"] = Serializer::write(m_roughness);
        json["base_color_texture"] = Serializer::write(m_base_color_texture);
        json["normal_texture"] = Serializer::write(m_normal_texture);
        json["metallic_roughness_texture"] = Serializer::write(m_metallic_roughness_texture);
        json["emissive_texture"] = Serializer::write(m_emissive_texture);

        file << json.dump(4);
        file.flush();
        // DO_DEBUG("Material: saved '{}'", absolute_path);
        return true;
    }

    ObjectHandle Material::getBaseColorTexture() const {
        if (auto* texture = ResourceManager::Self().findLoaded<Texture2D>(m_base_color_texture.getObjectID())) return texture->getHandle();
        return {};
    }

    ObjectHandle Material::getNormalTexture() const {
        if (auto* texture = ResourceManager::Self().findLoaded<Texture2D>(m_normal_texture.getObjectID())) return texture->getHandle();
        return {};
    }

    ObjectHandle Material::getMetallicRoughnessTexture() const {
        if (auto* texture = ResourceManager::Self().findLoaded<Texture2D>(m_metallic_roughness_texture.getObjectID())) return texture->getHandle();
        return {};
    }

    ObjectHandle Material::getEmissiveTexture() const {
        if (auto* texture = ResourceManager::Self().findLoaded<Texture2D>(m_emissive_texture.getObjectID())) return texture->getHandle();
        return {};
    }

    Material* Material::Create(const ObjectID& id, const MaterialAsset& asset) {
        DO_PROFILE_SCOPE_CATEGORY("Material::Create", "asset");
        if (!id.isValid()) {
            DO_ERROR("Material::Create: invalid object reference");
            return nullptr;
        }

        auto material = create_scope<Material>(id);
        Material* raw = material.get();
        raw->setColor(asset.getColor());
        raw->setEmissive(asset.getEmissive());
        raw->setMetallic(asset.getMetallic());
        raw->setRoughness(asset.getRoughness());
        raw->setBaseColorTexture(PPtr<Texture2D>(ObjectID{asset.getBaseColorTexture().getObjectID().asset_id, 0}));
        raw->setNormalTexture(PPtr<Texture2D>(ObjectID{asset.getNormalTexture().getObjectID().asset_id, 0}));
        raw->setMetallicRoughnessTexture(PPtr<Texture2D>(ObjectID{asset.getMetallicRoughnessTexture().getObjectID().asset_id, 0}));
        raw->setEmissiveTexture(PPtr<Texture2D>(ObjectID{asset.getEmissiveTexture().getObjectID().asset_id, 0}));
        raw->setName(asset.getName());
        const PPtr<Texture2D>* texture_refs[] = {
            &raw->getBaseColorTexturePtr(),
            &raw->getNormalTexturePtr(),
            &raw->getMetallicRoughnessTexturePtr(),
            &raw->getEmissiveTexturePtr()
        };
        for (const PPtr<Texture2D>* texture_ref : texture_refs) {
            if (texture_ref->getObjectID().isValid()) {
                (void)ResourceManager::Self().loadSync<Texture2D>(texture_ref->getObjectID());
            }
        }
        const InstanceID instance_id = raw->getInstanceID();
        s_material_cache.emplace(instance_id, std::move(material));
        DO_INFO("Material: created from asset '{}'", asset.getName());
        return raw;
    }

    void Material::Shutdown() {
        DO_PROFILE_SCOPE_CATEGORY("Material::Shutdown", "shutdown");
        DO_INFO("Material: releasing {} cached material(s)", s_material_cache.size());
        s_material_cache.clear();
    }

} // dodoe
