// do@Redlive

#include "sprite_manager.h"

#include "runtime/core/utils/common.h"
#include "runtime/resource/asset/importer/import_settings_io.h"
#include "runtime/resource/resource_manager.h"

namespace dodoe {

    Scope<Sprite> SpriteManager::s_fallback{};
    UnorderedMap<InstanceID, Scope<Sprite>> SpriteManager::s_sprite_manager{};
    UnorderedMap<ObjectID, Sprite*> SpriteManager::s_sprite_by_ref{};

    void SpriteManager::CreateFallback() {
        auto sprite_scope = create_scope<Sprite>(ObjectID{UUID(0), kFallbackObjectLocalId});
        Sprite* sprite = sprite_scope.get();
        sprite->setUVRect(0.0f, 0.0f, 1.0f, 1.0f);
        sprite->setPixelsPerUnit(kDefaultPixelsPerUnit);
        s_fallback = std::move(sprite_scope);
    }

    void SpriteManager::Initialize() {
        (void)GetFallback();
    }

    Sprite* SpriteManager::Create(const ObjectID& ref, const SpriteMeta& sprite_meta) {
        const UInt32 sprite_local_id = ref.local_id == 0u ? 1u : ref.local_id;
        const ObjectID sprite_ref{ref.asset_id, sprite_local_id};

        const auto cached = s_sprite_by_ref.find(sprite_ref);
        if (cached != s_sprite_by_ref.end()) {
            return cached->second;
        }

        Float u0 = 0.0f;
        Float v0 = 0.0f;
        Float u1 = 1.0f;
        Float v1 = 1.0f;

        Texture2D* texture = ResourceManager::Self().loadSync<Texture2D>(ObjectID{ref.asset_id, 0});
        if (texture && texture->getWidth() > 0 && texture->getHeight() > 0) {
            u0 = sprite_meta.slice_left / static_cast<Float>(texture->getWidth());
            u1 = sprite_meta.slice_right / static_cast<Float>(texture->getWidth());
            v0 = sprite_meta.slice_bottom / static_cast<Float>(texture->getHeight());
            v1 = sprite_meta.slice_top / static_cast<Float>(texture->getHeight());
        }

        auto sprite = create_scope<Sprite>(sprite_ref);
        Sprite* sprite_raw = sprite.get();
        sprite_raw->setTexture(texture ? texture->getHandle() : ObjectHandle{});
        sprite_raw->setUVRect(u0, v0, u1, v1);
        sprite_raw->setPixelsPerUnit(sprite_meta.ppu);
        const InstanceID instance_id = sprite_raw->getInstanceID();
        s_sprite_manager.emplace(instance_id, std::move(sprite));
        s_sprite_by_ref.emplace(sprite_ref, sprite_raw);
        return sprite_raw;
    }

    Sprite* SpriteManager::GetFallback() {
        if (!s_fallback) {
            CreateFallback();
        }
        return s_fallback.get();
    }

    void SpriteManager::Shutdown() {
        s_sprite_manager.clear();
        s_sprite_by_ref.clear();
        s_fallback = {};
    }

} // dodoe
