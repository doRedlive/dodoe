// do@Redlive

#include "resource_manager.h"

#include "runtime/core/meta/component_db.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/common.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/scene.h"
#include "runtime/resource/file/file_system.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/animation/animation.h"
#include "runtime/function/animation/anim_clip.h"
#include "runtime/function/animation/skeleton.h"
#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/render/pixel2d/tileset.h"
#include "runtime/function/render/pixel2d/sprite_manager.h"
#include "runtime/function/world/prefab.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/function/ui/ui_document.h"
#include "runtime/resource/asset/importer/import_settings_io.h"
#include "runtime/resource/asset/types/audio_clip_asset.h"
#include "runtime/resource/asset/types/anim2d_clip_asset.h"
#include "runtime/resource/asset/types/animator_controller_asset.h"
#include "runtime/resource/asset/types/cubemap_asset.h"
#include "runtime/resource/asset/types/material_asset.h"
#include "runtime/resource/asset/types/mesh_asset.h"
#include "runtime/resource/asset/types/prefab_asset.h"
#include "runtime/resource/asset/types/texture_asset.h"
#include "runtime/resource/asset/types/tileset_asset.h"
#include "runtime/resource/asset/types/ui_document_asset.h"

#include <memory>

namespace dodoe {

    template<typename T>
    static Bool ResolvePPtrReference(void* field_ptr) {
        auto* reference = static_cast<PPtr<T>*>(field_ptr);
        const ObjectID id = reference->getObjectID();
        if (!id.isValid()) {
            return true;
        }
        return ResourceManager::Self().loadObject<T>(id) != nullptr;
    }

    template<typename T>
    static Bool ResolvePPtrArrayReference(void* field_ptr) {
        auto* references = static_cast<DynamicArray<PPtr<T>>*>(field_ptr);
        Bool resolved = true;
        for (const auto& reference : *references) {
            const ObjectID id = reference.getObjectID();
            if (!id.isValid()) {
                continue;
            }
            if (!ResourceManager::Self().loadObject<T>(id)) {
                resolved = false;
            }
        }
        return resolved;
    }

    ResourceManager& ResourceManager::Self() {
        static ResourceManager instance;
        return instance;
    }

    void ResourceManager::resolveRuntimeReferences(Registry& reg) {
        static const UnorderedMap<String, Bool (*)(void*)> reference_resolvers = {
            {"PPtr<AnimatorController>", &ResolvePPtrReference<AnimatorController>},
            {"PPtr<AudioClip>", &ResolvePPtrReference<AudioClip>},
            {"PPtr<Material>", &ResolvePPtrReference<Material>},
            {"PPtr<Mesh>", &ResolvePPtrReference<Mesh>},
            {"PPtr<Prefab>", &ResolvePPtrReference<Prefab>},
            {"PPtr<Skeleton>", &ResolvePPtrReference<Skeleton>},
            {"PPtr<Sprite>", &ResolvePPtrReference<Sprite>},
            {"PPtr<Texture2D>", &ResolvePPtrReference<Texture2D>},
            {"PPtr<TextureCubemap>", &ResolvePPtrReference<TextureCubemap>},
            {"PPtr<Tileset>", &ResolvePPtrReference<Tileset>},
            {"PPtr<UIDocument>", &ResolvePPtrReference<UIDocument>},
            {"DynamicArray<PPtr<Material>>", &ResolvePPtrArrayReference<Material>},
            {"DynamicArray<PPtr<Tileset>>", &ResolvePPtrArrayReference<Tileset>}
        };

        Scene* scene = reg.scene_context;
        if (!scene) {
            return;
        }
        DynamicArray<Entity> entities = scene->getEntities();
        for (const ComponentDB::Entry& entry : ComponentDB::self().entries()) {
            if (!entry.getPtr) {
                continue;
            }
            TypeMeta meta = TypeMeta::newMetaFromName(entry.name);
            FieldAccessor* raw_fields = nullptr;
            const int field_count = meta.get_field_list(raw_fields);
            if (field_count <= 0 || !raw_fields) {
                delete[] raw_fields;
                continue;
            }
            const std::unique_ptr<FieldAccessor[]> fields(raw_fields);
            for (int field_index = 0; field_index < field_count; ++field_index) {
                FieldAccessor& field = fields[field_index];
                const auto resolver_it = reference_resolvers.find(String(field.getFieldTypeName()));
                if (resolver_it == reference_resolvers.end()) {
                    continue;
                }
                for (Entity entity : entities) {
                    if (!entry.contains(entity)) {
                        continue;
                    }
                    void* component = entry.get(entity);
                    if (!component) {
                        continue;
                    }
                    void* field_ptr = field.get(component);
                    if (field_ptr) {
                        (void)resolver_it->second(field_ptr);
                    }
                }
            }
        }
    }

    void ResourceManager::initialize(const ResourceManagerInitInfo& info) {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::initialize", "startup");
        m_asset_manager = AssetManager::Create({});
        SpriteManager::Initialize();
    }

    void ResourceManager::shutdown() {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::shutdown", "shutdown");
        SpriteManager::Shutdown();
        Material::Shutdown();
        Mesh::Shutdown();
        Anim2DClip::Shutdown();
        Skeleton::Shutdown();
        AnimClip::Shutdown();
        AnimatorController::Shutdown();
        Tileset::Shutdown();
        Prefab::Shutdown();
        TextureCubemap::Shutdown();
        UIDocument::Shutdown();
        AssetManager::Destroy(m_asset_manager);
    }

    Bool ResourceManager::loadAssets() {
        DO_PROFILE_SCOPE_CATEGORY("ResourceManager::loadAssets", "startup");
        return m_asset_manager->loadAssets();
    }

    Texture2D* ResourceManager::loadTexture2D(const ObjectID& id) {
        TextureAsset* asset = m_asset_manager->loadAssetSync<TextureAsset>(id.asset_id);
        if (!asset) {
            DO_WARN("ResourceManager: texture asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return nullptr;
        }
        return Texture2D::Create(id, *asset);
    }

    Sprite* ResourceManager::loadSprite(const ObjectID& id) {
        Asset* asset = m_asset_manager->findAsset(id.asset_id);
        if (!asset || asset->getType() != AssetType::Texture) {
            DO_WARN("ResourceManager: loadSprite texture asset not registered (asset_id={}, local_id={})",
                static_cast<UInt64>(id.asset_id), id.local_id);
            return nullptr;
        }

        SpriteMeta sprite_meta{};
        const FsPath meta_path = FileSystem::RelativeToAbsolute(asset->getSourcePath(), m_asset_manager->getAssetDir());
        ImportSettings settings;
        if (ImportSettingsIO::Load(meta_path, settings)) {
            if (settings.settings.contains("pixelsPerUnit") && settings.settings["pixelsPerUnit"].is_number()) {
                sprite_meta.ppu = settings.settings["pixelsPerUnit"].get<Float>();
            }
            const UInt32 wanted = id.local_id == 0u ? 1u : id.local_id;
            for (const auto& sprite : settings.sprites) {
                if (sprite.local_id == wanted) {
                    sprite_meta = sprite;
                    break;
                }
            }
        }
        return SpriteManager::Create(id, sprite_meta);
    }

    Material* ResourceManager::loadMaterial(const ObjectID& id) {
        MaterialAsset* asset = m_asset_manager->loadAssetSync<MaterialAsset>(id.asset_id);
        if (!asset) {
            DO_WARN("ResourceManager: material asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return nullptr;
        }
        return Material::Create(id, *asset);
    }

    Anim2DClip* ResourceManager::loadAnim2DClip(const ObjectID& id) {
        Anim2DClipAsset* asset = m_asset_manager->loadAssetSync<Anim2DClipAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Anim2DClip::Create(id, *asset);
    }

    Skeleton* ResourceManager::loadSkeleton(const ObjectID& id) {
        Skeleton* skeleton = Skeleton::Create(id);
        if (!skeleton) {
            return nullptr;
        }
        if (skeleton->getNodeCount() > 0) {
            return skeleton;
        }
        if (id.local_id != Skeleton::kLocalId) {
            return skeleton;
        }
        if (!m_asset_manager->loadAssetSync<MeshAsset>(id.asset_id)) {
            DO_WARN("ResourceManager: skeleton asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return skeleton;
        }
        return Skeleton::Create(id);
    }

    AnimClip* ResourceManager::loadAnimClip(const ObjectID& id) {
        AnimClip* clip = AnimClip::Create(id);
        if (!clip) {
            return nullptr;
        }
        if (!clip->channels.empty() || clip->duration > 0.0f) {
            return clip;
        }
        if (!m_asset_manager->loadAssetSync<MeshAsset>(id.asset_id)) {
            DO_WARN("ResourceManager: anim clip asset not loadable (asset_id={})", static_cast<UInt64>(id.asset_id));
            return clip;
        }
        return AnimClip::Create(id);
    }

    AnimatorController* ResourceManager::loadAnimatorController(const ObjectID& id) {
        AnimatorControllerAsset* asset = m_asset_manager->loadAssetSync<AnimatorControllerAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        AnimatorController* controller = AnimatorController::Create(id, *asset);
        if (!controller) {
            return nullptr;
        }
        for (Size_t i = 0; i < controller->getStateCount(); ++i) {
            const AnimatorClipRef& clip_ref = controller->getState(i).clip;
            if (clip_ref.type == AnimatorClipType::Clip2D && clip_ref.clip_2d.getObjectID().isValid()) {
                (void)loadObject<Anim2DClip>(clip_ref.clip_2d.getObjectID());
            } else if (clip_ref.type == AnimatorClipType::Clip3D && clip_ref.clip_3d.getObjectID().isValid()) {
                (void)loadObject<AnimClip>(clip_ref.clip_3d.getObjectID());
            }
        }
        return controller;
    }

    Tileset* ResourceManager::loadTileset(const ObjectID& id) {
        TilesetAsset* asset = m_asset_manager->loadAssetSync<TilesetAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Tileset::Create(id, *asset);
    }

    Mesh* ResourceManager::loadMesh(const ObjectID& id) {
        MeshAsset* asset = m_asset_manager->loadAssetSync<MeshAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Mesh::Create(id, *asset);
    }

    AudioClip* ResourceManager::loadAudioClip(const ObjectID& id) {
        Asset* asset = m_asset_manager->findAsset(id.asset_id);
        if (!asset || asset->getType() != AssetType::Audio) {
            return nullptr;
        }
        auto* clip_asset = static_cast<AudioClipAsset*>(asset);
        return clip_asset->getClip();
    }

    Prefab* ResourceManager::loadPrefab(const ObjectID& id) {
        PrefabAsset* asset = m_asset_manager->loadAssetSync<PrefabAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return Prefab::Create(id, *asset);
    }

    TextureCubemap* ResourceManager::loadCubemapTexture(const ObjectID& id) {
        CubemapAsset* asset = m_asset_manager->loadAssetSync<CubemapAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return TextureCubemap::Create(id, *asset);
    }

    UIDocument* ResourceManager::loadUIDocument(const ObjectID& id) {
        UIDocumentAsset* asset = m_asset_manager->loadAssetSync<UIDocumentAsset>(id.asset_id);
        if (!asset) {
            return nullptr;
        }
        return UIDocument::Create(id, *asset);
    }

} // dodoe
