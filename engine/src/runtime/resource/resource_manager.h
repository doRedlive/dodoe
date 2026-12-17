// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/utils/util.h"
#include "runtime/core/object/object.h"
#include "runtime/core/object/pptr.h"
#include "asset/asset_manager.h"

#include <mutex>
#include <shared_mutex>
#include <thread>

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
        enum class ResourceKind : UInt8 {
            Texture2D, TextureCubemap, Sprite, Material, Anim2DClip, Skeleton, AnimClip,
            AnimatorController, Tileset, Mesh, AudioClip, Prefab, UIDocument
        };
        struct ResourceRequest {
            ObjectID id{};
            FileID path{};
            ResourceKind kind{ResourceKind::Texture2D};
            Bool by_path{false};
        };
        using LoadedResourceMap = UnorderedMap<ObjectID, ObjectHandle>;
        using LoadedPathMap = UnorderedMap<FileID, ObjectHandle>;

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
        void processPendingResourceRequests();

        template<typename T>
        [[nodiscard]] DynamicArray<AssetHandle<T>> getAssets() const {
            return m_asset_manager->getAssets<T>();
        }

        template<typename T>
        [[nodiscard]] T* findLoaded(const ObjectID& id) const {
            std::shared_lock<std::shared_mutex> lock(m_resource_mutex);
            const auto it = m_loaded_resources.find(id);
            if (it == m_loaded_resources.end()) return nullptr;
            Object* object = it->second.get();
            if (!object || String(object->getObjectTypeName()) != String(detail::ObjectTypeName<T>::kValue)) return nullptr;
            return static_cast<T*>(object);
        }

        template<typename T>
        void requestLoad(const ObjectID& id) {
            if (!id.isValid()) return;
            if (findLoaded<T>(id)) return;
            enqueueResourceRequest(id, {}, resourceKind<T>(), false);
        }

        template<typename T>
        void requestLoadByPath(const FileID& path) {
            if (!path.isValid()) return;
            if (T* loaded = findLoadedByPath<T>(path)) {
                if (std::this_thread::get_id() == m_game_thread_id) publishLoadedPath(path, loaded->getHandle());
                return;
            }
            enqueueResourceRequest({}, path, resourceKind<T>(), true);
        }

        template<typename T>
        [[nodiscard]] T* findLoadedByPath(const FileID& path) const {
            if (!path.isValid()) return nullptr;
            if (std::this_thread::get_id() != m_game_thread_id) {
                std::shared_lock<std::shared_mutex> lock(m_resource_mutex);
                const auto it = m_loaded_paths.find(path);
                if (it == m_loaded_paths.end()) return nullptr;
                Object* object = it->second.get();
                if (!object || String(object->getObjectTypeName()) != String(detail::ObjectTypeName<T>::kValue)) return nullptr;
                return static_cast<T*>(object);
            }
            ObjectID id;
            if constexpr (std::is_same_v<T, Sprite>) id = m_asset_manager->resolveSubObjectRef(path, 0);
            else id = m_asset_manager->resolvePathToRef(path);
            return id.isValid() ? findLoaded<T>(id) : nullptr;
        }

        template<typename T>
        [[nodiscard]] T* loadSync(const ObjectID& id) {
            const Bool on_game_thread = std::this_thread::get_id() == m_game_thread_id;
            DO_ASSERT(on_game_thread, "ResourceManager::loadSync must run on the GameThread");
            if (!on_game_thread) return nullptr;
            if (!id.isValid()) return nullptr;
            if (T* object = findLoaded<T>(id)) return object;
            const InstanceID instance_id = Object::FindInstanceID(id);
            if (instance_id != 0) {
                Object* registered = Object::FindObjectFromInstanceID(instance_id);
                if (registered && String(registered->getObjectTypeName()) == String(detail::ObjectTypeName<T>::kValue)) {
                    auto* loaded = static_cast<T*>(registered);
                    publishLoadedResource(id, loaded->getHandle());
                    return loaded;
                }
            }
            T* object = nullptr;
            if constexpr (std::is_same_v<T, Texture2D>) object = loadTexture2D(id);
            else if constexpr (std::is_same_v<T, TextureCubemap>) object = loadCubemapTexture(id);
            else if constexpr (std::is_same_v<T, Sprite>) object = loadSprite(id);
            else if constexpr (std::is_same_v<T, Material>) object = loadMaterial(id);
            else if constexpr (std::is_same_v<T, Anim2DClip>) object = loadAnim2DClip(id);
            else if constexpr (std::is_same_v<T, Skeleton>) object = loadSkeleton(id);
            else if constexpr (std::is_same_v<T, AnimClip>) object = loadAnimClip(id);
            else if constexpr (std::is_same_v<T, AnimatorController>) object = loadAnimatorController(id);
            else if constexpr (std::is_same_v<T, Tileset>) object = loadTileset(id);
            else if constexpr (std::is_same_v<T, Mesh>) object = loadMesh(id);
            else if constexpr (std::is_same_v<T, AudioClip>) object = loadAudioClip(id);
            else if constexpr (std::is_same_v<T, Prefab>) object = loadPrefab(id);
            else if constexpr (std::is_same_v<T, UIDocument>) object = loadUIDocument(id);
            else static_assert(detail::always_false<T>::value, "ResourceManager::loadSync: unsupported type");
            if (object) publishLoadedResource(id, object->getHandle());
            return object;
        }

        template<typename T>
        [[nodiscard]] T* loadSyncByPath(const FileID& file_id) {
            const Bool on_game_thread = std::this_thread::get_id() == m_game_thread_id;
            DO_ASSERT(on_game_thread, "ResourceManager::loadSyncByPath must run on the GameThread");
            if (!on_game_thread) return nullptr;
            if (!file_id.isValid()) return nullptr;
            ObjectID id;
            if constexpr (std::is_same_v<T, Sprite>) id = m_asset_manager->resolveSubObjectRef(file_id, 0);
            else id = m_asset_manager->resolvePathToRef(file_id);
            if (!id.isValid()) return nullptr;
            T* object = loadSync<T>(id);
            if (object) publishLoadedPath(file_id, object->getHandle());
            return object;
        }

    private:
        ResourceManager() = default;
        Scope<AssetManager> m_asset_manager{nullptr};
        std::thread::id m_game_thread_id{};
        mutable std::shared_mutex m_resource_mutex{};
        LoadedResourceMap m_loaded_resources{};
        LoadedPathMap m_loaded_paths{};
        DynamicArray<ResourceRequest> m_pending_requests{};

        template<typename T>
        static consteval ResourceKind resourceKind() {
            if constexpr (std::is_same_v<T, Texture2D>) return ResourceKind::Texture2D;
            else if constexpr (std::is_same_v<T, TextureCubemap>) return ResourceKind::TextureCubemap;
            else if constexpr (std::is_same_v<T, Sprite>) return ResourceKind::Sprite;
            else if constexpr (std::is_same_v<T, Material>) return ResourceKind::Material;
            else if constexpr (std::is_same_v<T, Anim2DClip>) return ResourceKind::Anim2DClip;
            else if constexpr (std::is_same_v<T, Skeleton>) return ResourceKind::Skeleton;
            else if constexpr (std::is_same_v<T, AnimClip>) return ResourceKind::AnimClip;
            else if constexpr (std::is_same_v<T, AnimatorController>) return ResourceKind::AnimatorController;
            else if constexpr (std::is_same_v<T, Tileset>) return ResourceKind::Tileset;
            else if constexpr (std::is_same_v<T, Mesh>) return ResourceKind::Mesh;
            else if constexpr (std::is_same_v<T, AudioClip>) return ResourceKind::AudioClip;
            else if constexpr (std::is_same_v<T, Prefab>) return ResourceKind::Prefab;
            else if constexpr (std::is_same_v<T, UIDocument>) return ResourceKind::UIDocument;
            else static_assert(detail::always_false<T>::value, "ResourceManager::requestLoad: unsupported type");
        }

        void enqueueResourceRequest(const ObjectID& id, const FileID& path, ResourceKind kind, Bool by_path);
        void publishLoadedResource(const ObjectID& id, ObjectHandle handle);
        void publishLoadedPath(const FileID& path, ObjectHandle handle);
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
