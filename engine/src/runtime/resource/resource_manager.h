// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/utils/util.h"
#include "runtime/core/object/object.h"
#include "runtime/core/object/pptr.h"
#include "asset/asset_manager.h"

namespace dodoe {

    class Texture2D;
    class Sprite;
    class Material;
    class Anim2DClip;
    class Skeleton;
    class AnimClip;
    class AnimatorController;
    class Tileset;
    class Mesh;
    class AudioClip;
    class Prefab;
    class TextureCubemap;
    class UIDocument;
    class Registry;

    namespace detail {

        template<typename...>
        struct always_false { static constexpr bool value = false; };

        template<typename T>
        struct ObjectTypeName;
        template<>
        struct ObjectTypeName<Texture2D> { static constexpr const char* kValue = "Texture2D"; };
        template<>
        struct ObjectTypeName<Sprite> { static constexpr const char* kValue = "Sprite"; };
        template<>
        struct ObjectTypeName<Material> { static constexpr const char* kValue = "Material"; };
        template<>
        struct ObjectTypeName<Anim2DClip> { static constexpr const char* kValue = "Anim2DClip"; };
        template<>
        struct ObjectTypeName<Skeleton> { static constexpr const char* kValue = "Skeleton"; };
        template<>
        struct ObjectTypeName<AnimClip> { static constexpr const char* kValue = "AnimClip"; };
        template<>
        struct ObjectTypeName<AnimatorController> { static constexpr const char* kValue = "AnimatorController"; };
        template<>
        struct ObjectTypeName<Tileset> { static constexpr const char* kValue = "Tileset"; };
        template<>
        struct ObjectTypeName<Mesh> { static constexpr const char* kValue = "Mesh"; };
        template<>
        struct ObjectTypeName<AudioClip> { static constexpr const char* kValue = "AudioClip"; };
        template<>
        struct ObjectTypeName<Prefab> { static constexpr const char* kValue = "Prefab"; };
        template<>
        struct ObjectTypeName<TextureCubemap> { static constexpr const char* kValue = "TextureCubemap"; };
        template<>
        struct ObjectTypeName<UIDocument> { static constexpr const char* kValue = "UIDocument"; };

    } // namespace detail

    struct ResourceManagerInitInfo {
        FsPath project_path;
    };

    class DODOE_API ResourceManager {
    public:
        static ResourceManager& Self();

        ResourceManager(const ResourceManager&) = delete;
        ResourceManager& operator=(const ResourceManager&) = delete;
        ResourceManager(ResourceManager&&) = delete;
        ResourceManager& operator=(ResourceManager&&) = delete;

        void initialize(const ResourceManagerInitInfo& info);
        void shutdown();

        [[nodiscard]] AssetManager* getAssetManager() const { return m_asset_manager.get(); }

        Bool loadAssets();
        [[nodiscard]] auto loadAssetsAsync() const { return m_asset_manager->loadAssetsAsync(); }

        void resolveRuntimeReferences(Registry& reg);

        template<typename T>
        [[nodiscard]] ObjectHandle getObject(const ObjectID& id) {
            if (T* object = loadObject<T>(id)) {
                return object->getHandle();
            }
            return {};
        }

        template<typename T>
        [[nodiscard]] DynamicArray<AssetHandle<T>> getAssets() const {
            return m_asset_manager->getAssets<T>();
        }

        [[nodiscard]] ObjectHandle findObject(const ObjectID& id) const {
            const InstanceID inst = Object::FindInstanceID(id);
            if (inst == 0) {
                return {};
            }
            Object* obj = Object::FindObjectFromInstanceID(inst);
            return obj ? obj->getHandle() : ObjectHandle{};
        }

        template<typename T>
        [[nodiscard]] ObjectHandle findObject(const ObjectID& id) const {
            if (T* loaded = findLoaded<T>(id)) {
                return loaded->getHandle();
            }
            return {};
        }

        template<typename T>
        [[nodiscard]] T* findLoaded(const ObjectID& id) const {
            const InstanceID inst = Object::FindInstanceID(id);
            if (inst == 0) {
                return nullptr;
            }
            Object* obj = Object::FindObjectFromInstanceID(inst);
            if (!obj || String(obj->getObjectTypeName()) != String(detail::ObjectTypeName<T>::kValue)) {
                return nullptr;
            }
            return static_cast<T*>(obj);
        }

        template<typename T>
        [[nodiscard]] T* loadObject(const ObjectID& id) {
            if (T* loaded = findLoaded<T>(id)) {
                return loaded;
            }
            if constexpr (std::is_same_v<T, Texture2D>) {
                return loadTexture2D(id);
            } else if constexpr (std::is_same_v<T, Sprite>) {
                return loadSprite(id);
            } else if constexpr (std::is_same_v<T, Material>) {
                return loadMaterial(id);
            } else if constexpr (std::is_same_v<T, Anim2DClip>) {
                return loadAnim2DClip(id);
            } else if constexpr (std::is_same_v<T, Skeleton>) {
                return loadSkeleton(id);
            } else if constexpr (std::is_same_v<T, AnimClip>) {
                return loadAnimClip(id);
            } else if constexpr (std::is_same_v<T, AnimatorController>) {
                return loadAnimatorController(id);
            } else if constexpr (std::is_same_v<T, Tileset>) {
                return loadTileset(id);
            } else if constexpr (std::is_same_v<T, Mesh>) {
                return loadMesh(id);
            } else if constexpr (std::is_same_v<T, AudioClip>) {
                return loadAudioClip(id);
            } else if constexpr (std::is_same_v<T, Prefab>) {
                return loadPrefab(id);
            } else if constexpr (std::is_same_v<T, TextureCubemap>) {
                return loadCubemapTexture(id);
            } else if constexpr (std::is_same_v<T, UIDocument>) {
                return loadUIDocument(id);
            } else {
                static_assert(detail::always_false<T>::value, "ResourceManager::loadObject: unsupported type");
            }
        }

        template<typename T>
        [[nodiscard]] T* loadObjectByPath(const FileID& file_id) {
            if (!file_id.isValid()) {
                return nullptr;
            }
            ObjectID ref;
            if constexpr (std::is_same_v<T, Sprite>) {
                ref = m_asset_manager->resolveSubObjectRef(file_id, 0);
            } else {
                ref = m_asset_manager->resolvePathToRef(file_id);
            }
            if (!ref.isValid()) {
                return nullptr;
            }
            return loadObject<T>(ref);
        }

    private:
        ResourceManager() = default;
        Scope<AssetManager> m_asset_manager{nullptr};

        Texture2D* loadTexture2D(const ObjectID& id);
        Sprite* loadSprite(const ObjectID& id);
        Material* loadMaterial(const ObjectID& id);
        Anim2DClip* loadAnim2DClip(const ObjectID& id);
        Skeleton* loadSkeleton(const ObjectID& id);
        AnimClip* loadAnimClip(const ObjectID& id);
        AnimatorController* loadAnimatorController(const ObjectID& id);
        Tileset* loadTileset(const ObjectID& id);
        Mesh* loadMesh(const ObjectID& id);
        AudioClip* loadAudioClip(const ObjectID& id);
        Prefab* loadPrefab(const ObjectID& id);
        TextureCubemap* loadCubemapTexture(const ObjectID& id);
        UIDocument* loadUIDocument(const ObjectID& id);
    };

    template<typename T>
    T* AssetHandle<T>::get() const {
        if (!m_id.isValid()) {
            return nullptr;
        }
        Asset* asset = ResourceManager::Self().getAssetManager()->findAsset(m_id.asset_id);
        if (asset) {
            return static_cast<T*>(asset);
        }
        return nullptr;
    }

    template<typename T>
    T* AssetHandle<T>::operator->() const {
        return get();
    }

    template<typename T>
    T& AssetHandle<T>::operator*() const {
        return *get();
    }

    template<typename T>
    Bool AssetHandle<T>::isLoaded() const {
        T* asset = get();
        return asset && asset->isLoaded();
    }

} // dodoe
