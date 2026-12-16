// do@Redlive

#include "lua_resource_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/function/animation/anim2d_clip.h"
#include "runtime/function/animation/anim_clip.h"
#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/animation/skeleton.h"
#include "runtime/function/audio/audio_clip.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/render/pixel2d/sprite.h"
#include "runtime/function/render/pixel2d/tileset.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/function/ui/ui_document.h"
#include "runtime/function/world/prefab.h"
#include "runtime/resource/file/file_id.h"
#include "runtime/resource/resource_manager.h"

#include <sol/sol.hpp>

namespace dodoe {

    std::string LuaResourceRefBase::getName() const {
        const Object* object = handle.get();
        return object ? std::string(object->getName()) : std::string{};
    }

    std::string LuaResourceRefBase::getTypeName() const {
        const Object* object = handle.get();
        return object ? std::string(object->getObjectTypeName()) : std::string{};
    }

    namespace {

        template <typename T>
        sol::object LoadResource(sol::state_view lua, const std::string& path) {
            if (path.empty()) return sol::make_object(lua, sol::lua_nil);
            ResourceManager& resources = ResourceManager::Self();
            if (!resources.getAssetManager()) return sol::make_object(lua, sol::lua_nil);
            T* object = resources.loadObjectByPath<T>(FileID(String(path)));
            if (!object) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, LuaResourceRef<T>{object->getHandle()});
        }

        template <typename T>
        void RegisterResourceType(sol::state_view lua,
                                  sol::usertype<LuaResourceManagerHandle>& manager_type,
                                  const char* lua_type_name,
                                  const char* loader_name) {
            using Ref = LuaResourceRef<T>;
            auto type = lua.new_usertype<Ref>(lua_type_name, sol::no_constructor,
                "isValid", [](const Ref& resource) { return resource.isValid(); },
                "getName", [](const Ref& resource) { return resource.getName(); },
                "getTypeName", [](const Ref& resource) { return resource.getTypeName(); });

            if constexpr (std::is_same_v<T, Texture2D> || std::is_same_v<T, TextureCubemap>) {
                type["width"] = sol::property([](const Ref& resource) {
                    const T* texture = resource.get();
                    return texture ? texture->getWidth() : 0;
                });
                type["height"] = sol::property([](const Ref& resource) {
                    const T* texture = resource.get();
                    return texture ? texture->getHeight() : 0;
                });
            }
            if constexpr (std::is_same_v<T, TextureCubemap>) {
                type["faceSize"] = sol::property([](const Ref& resource) {
                    const TextureCubemap* texture = resource.get();
                    return texture ? texture->getFaceSize() : 0;
                });
            }
            if constexpr (std::is_same_v<T, Sprite>) {
                type["pixelsPerUnit"] = sol::property([](const Ref& resource) {
                    const Sprite* sprite = resource.get();
                    return sprite ? sprite->getPixelsPerUnit() : 0.0f;
                });
                type["atlasIndex"] = sol::property([](const Ref& resource) {
                    const Sprite* sprite = resource.get();
                    return sprite ? sprite->getAtlasIndex() : 0u;
                });
                type["uvMinX"] = sol::property([](const Ref& resource) {
                    const Sprite* sprite = resource.get();
                    return sprite ? sprite->getUVMinX() : 0.0f;
                });
                type["uvMinY"] = sol::property([](const Ref& resource) {
                    const Sprite* sprite = resource.get();
                    return sprite ? sprite->getUVMinY() : 0.0f;
                });
                type["uvMaxX"] = sol::property([](const Ref& resource) {
                    const Sprite* sprite = resource.get();
                    return sprite ? sprite->getUVMaxX() : 0.0f;
                });
                type["uvMaxY"] = sol::property([](const Ref& resource) {
                    const Sprite* sprite = resource.get();
                    return sprite ? sprite->getUVMaxY() : 0.0f;
                });
                type["texture"] = sol::property([lua](const Ref& resource) -> sol::object {
                    const Sprite* sprite = resource.get();
                    const Texture2D* texture = sprite ? sprite->getTexture().getAs<Texture2D>() : nullptr;
                    return texture
                        ? sol::make_object(lua, LuaResourceRef<Texture2D>{texture->getHandle()})
                        : sol::make_object(lua, sol::lua_nil);
                });
            }
            if constexpr (std::is_same_v<T, Material>) {
                type["metallic"] = sol::property([](const Ref& resource) {
                    const Material* material = resource.get();
                    return material ? material->getMetallic() : 0.0f;
                });
                type["baseColorTexture"] = sol::property([lua](const Ref& resource) -> sol::object {
                    const Material* material = resource.get();
                    const ObjectHandle texture_handle = material ? material->getBaseColorTexture() : ObjectHandle{};
                    return texture_handle.isValid()
                        ? sol::make_object(lua, LuaResourceRef<Texture2D>{texture_handle})
                        : sol::make_object(lua, sol::lua_nil);
                });
                type["roughness"] = sol::property([](const Ref& resource) {
                    const Material* material = resource.get();
                    return material ? material->getRoughness() : 0.0f;
                });
            }
            if constexpr (std::is_same_v<T, Mesh>) {
                type["meshName"] = sol::property([](const Ref& resource) {
                    const Mesh* mesh = resource.get();
                    return mesh ? std::string(mesh->getName()) : std::string{};
                });
                type["isSkinned"] = sol::property([](const Ref& resource) {
                    const Mesh* mesh = resource.get();
                    return mesh && mesh->isSkinned();
                });
            }
            if constexpr (std::is_same_v<T, AudioClip>) {
                type["durationSeconds"] = sol::property([](const Ref& resource) {
                    const AudioClip* clip = resource.get();
                    return clip ? clip->getDurationSeconds() : 0.0f;
                });
                type["sampleRate"] = sol::property([](const Ref& resource) {
                    const AudioClip* clip = resource.get();
                    return clip ? clip->getSampleRate() : 0u;
                });
                type["channelCount"] = sol::property([](const Ref& resource) {
                    const AudioClip* clip = resource.get();
                    return clip ? clip->getChannelCount() : 0u;
                });
            }
            manager_type.set_function(loader_name, [lua](const LuaResourceManagerHandle&, const std::string& path) {
                return LoadResource<T>(lua, path);
            });
        }

    } // namespace

    void RegisterLuaResourceBindings(sol::state_view lua, sol::table dodoe_api) {
        sol::usertype<LuaResourceManagerHandle> manager_type = lua.new_usertype<LuaResourceManagerHandle>(
            "ResourceManager", sol::no_constructor,
            "isValid", [](const LuaResourceManagerHandle& handle) {
                return handle.manager == &ResourceManager::Self();
            });
        RegisterResourceType<Texture2D>(lua, manager_type, "Texture2D", "loadTexture2D");
        RegisterResourceType<TextureCubemap>(lua, manager_type, "TextureCubemap", "loadTextureCubemap");
        RegisterResourceType<Sprite>(lua, manager_type, "Sprite", "loadSprite");
        RegisterResourceType<Material>(lua, manager_type, "Material", "loadMaterial");
        RegisterResourceType<Mesh>(lua, manager_type, "Mesh", "loadMesh");
        RegisterResourceType<AudioClip>(lua, manager_type, "AudioClip", "loadAudioClip");
        RegisterResourceType<Anim2DClip>(lua, manager_type, "Anim2DClip", "loadAnim2DClip");
        RegisterResourceType<Skeleton>(lua, manager_type, "Skeleton", "loadSkeleton");
        RegisterResourceType<AnimClip>(lua, manager_type, "AnimClip", "loadAnimClip");
        RegisterResourceType<AnimatorController>(lua, manager_type, "AnimatorController", "loadAnimatorController");
        RegisterResourceType<Tileset>(lua, manager_type, "Tileset", "loadTileset");
        RegisterResourceType<Prefab>(lua, manager_type, "Prefab", "loadPrefab");
        RegisterResourceType<UIDocument>(lua, manager_type, "UIDocument", "loadUIDocument");
        dodoe_api.set_function("getResourceManager", [lua]() -> sol::object {
            return sol::make_object(lua, LuaResourceManagerHandle{&ResourceManager::Self()});
        });
    }

} // namespace dodoe

#endif
