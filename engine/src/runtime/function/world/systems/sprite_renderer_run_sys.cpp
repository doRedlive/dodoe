// do@Redlive

#include "sprite_renderer_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_pipeline/renderer.h"
#include "runtime/function/render/render_scene/sprite_render_object.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/file/file_id.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    SpriteRendererRunSystem::~SpriteRendererRunSystem() = default;

    SystemAccess SpriteRendererRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<IDComponent, TransformComponent, SpriteRendererComponent, ActiveComponent, HierarchyComponent>()
            .build();
    }

    void SpriteRendererRunSystem::update(Registry& reg, float dt) {
        (void)dt;

        auto sprite_view = reg.view<IDComponent, TransformComponent, SpriteRendererComponent>();
        UnorderedSet<UUID> active_sprites{};

        for (auto entity : sprite_view) {
            if (!entity.activeInHierarchy()) {
                continue;
            }
            auto& id = entity.getComponent<IDComponent>();
            auto& transform = entity.getComponent<TransformComponent>();
            auto& sr = entity.getComponent<SpriteRendererComponent>();
            active_sprites.insert(id.id);

            const Bool needs_sync = needsSync(entity);
            const Bool sync_completed = syncSpriteRenderer(entity);
            if (needs_sync && !sync_completed) continue;
            m_transform_revisions[id.id] = transform.world_revision;
            m_sorting_keys[id.id] = MakeSpriteSortingKey(sr.sorting_layer, sr.order_in_layer);
            m_depths[id.id] = sr.depth;

            id.dirty = false;
            sr.dirty = false;
        }

        pruneRemovedSprites(active_sprites);
    }

    bool SpriteRendererRunSystem::syncSpriteRenderer(Entity entity) {
        auto& id = entity.getComponent<IDComponent>();
        auto& transform = entity.getComponent<TransformComponent>();
        auto& sr = entity.getComponent<SpriteRendererComponent>();

        if (!needsSync(entity)) {
            return false;
        }

        UInt32 flags = 0;
        if (sr.flip) {
            flags |= kSpriteFlagFlipX;
        }

        auto sprite_object = create_scope<SpriteRenderObject>();
        sprite_object->setUUID(id.id);

        Sprite* resolved = sr.animation_sprite_override.getAs<Sprite>();
        ObjectHandle sprite_handle = sr.animation_sprite_override;
        if (!resolved) {
            const ObjectID sprite_id = sr.sprite.getObjectID();
            if (sprite_id.isValid()) {
                auto& resources = ResourceManager::Self();
                resources.requestLoad<Sprite>(sprite_id);
                resolved = resources.findLoaded<Sprite>(sprite_id);
                if (!resolved) return false;
                sprite_handle = resolved->getHandle();
            }
        }

        if (resolved) {
            sprite_object->setSprite(sprite_handle);
            const Vector2f natural = computeSpriteNaturalSize(resolved);
            Matrix4f world = Math::Scale(transform.world_matrix, Vector3f(natural.x, natural.y, 1.0f));
            sprite_object->setWorldTransform(world);
        } else {
            sprite_object->setUVRect(0.0f, 0.0f, 1.0f, 1.0f);
            sprite_object->setWorldTransform(transform.world_matrix);
        }

        sprite_object->setColor(sr.color.to_rgba32());
        sprite_object->setSortingKey(MakeSpriteSortingKey(sr.sorting_layer, sr.order_in_layer));
        sprite_object->setPositionZ(transform.world_matrix[3].z + sr.depth);
        sprite_object->setFlags(flags);
        sprite_object->setVisible(true);

        RenderCommandQueue::AddSprite(std::move(sprite_object));
        m_submitted_sprites.insert(id.id);
        return true;
    }

    void SpriteRendererRunSystem::pruneRemovedSprites(const UnorderedSet<UUID>& active_sprites) {
        for (auto it = m_submitted_sprites.begin(); it != m_submitted_sprites.end();) {
            if (active_sprites.find(*it) == active_sprites.end()) {
                RenderCommandQueue::RemoveSprite(*it);
                m_transform_revisions.erase(*it);
                m_sorting_keys.erase(*it);
                m_depths.erase(*it);
                it = m_submitted_sprites.erase(it);
                continue;
            }
            ++it;
        }
    }

    bool SpriteRendererRunSystem::needsSync(Entity entity) const {
        const auto& id = entity.getComponent<IDComponent>();
        const auto& transform = entity.getComponent<TransformComponent>();
        const auto& sr = entity.getComponent<SpriteRendererComponent>();

        const auto revision_it = m_transform_revisions.find(id.id);
        const bool transform_changed = revision_it == m_transform_revisions.end() ||
            revision_it->second != transform.world_revision;
        const auto sorting_it = m_sorting_keys.find(id.id);
        const auto depth_it = m_depths.find(id.id);
        return m_submitted_sprites.find(id.id) == m_submitted_sprites.end() ||
            sorting_it == m_sorting_keys.end() || sorting_it->second != MakeSpriteSortingKey(sr.sorting_layer, sr.order_in_layer) ||
            depth_it == m_depths.end() || depth_it->second != sr.depth ||
            transform_changed ||
            id.dirty ||
            sr.dirty;
    }

    Vector2f SpriteRendererRunSystem::computeSpriteNaturalSize(const Sprite* sprite) const {
        return sprite->getNaturalSize();
    }

} // dodoe
