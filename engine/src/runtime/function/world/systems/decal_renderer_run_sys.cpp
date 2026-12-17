// do@Redlive

#include "decal_renderer_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_scene/decal_render_object.h"
#include "runtime/function/render/render_system.h"
#include "runtime/resource/resource_manager.h"

namespace dodoe {

    SystemAccess DecalRendererRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<TransformComponent, ActiveComponent>()
            .writesComponents<IDComponent, DecalRendererComponent, HierarchyComponent>()
            .build();
    }

    void DecalRendererRunSystem::update(Registry& reg, Float dt) {
        (void)dt;
        if (!GetRenderSystem()) {
            return;
        }

        auto view = reg.view<IDComponent, TransformComponent, DecalRendererComponent>();
        UnorderedSet<UUID> active_decals{};
        for (auto entity : view) {
            auto& id = entity.getComponent<IDComponent>();
            auto& decal = entity.getComponent<DecalRendererComponent>();
            if (!entity.activeInHierarchy() || !decal.enabled) {
                continue;
            }

            active_decals.insert(id.id);
            const Bool needs_sync = needsSync(entity);
            const Bool sync_completed = syncDecal(entity);
            if (needs_sync && !sync_completed) continue;
            m_transform_revisions[id.id] = entity.getComponent<TransformComponent>().world_revision;
            id.dirty = false;
            decal.dirty = false;
            if (entity.hasComponent<HierarchyComponent>()) {
                entity.getComponent<HierarchyComponent>().dirty = false;
            }
        }

        pruneRemoved(active_decals);
    }

    void DecalRendererRunSystem::finalize(Registry& reg) {
        (void)reg;
        while (!m_submitted_decals.empty()) {
            removeDecal(*m_submitted_decals.begin());
        }
        m_transform_revisions.clear();
    }

    Bool DecalRendererRunSystem::syncDecal(Entity entity) {
        if (!GetRenderSystem()) {
            return false;
        }

        auto& id = entity.getComponent<IDComponent>();
        auto& transform = entity.getComponent<TransformComponent>();
        auto& component = entity.getComponent<DecalRendererComponent>();
        if (!needsSync(entity)) {
            return false;
        }

        auto& resources = ResourceManager::Self();
        const ObjectID texture_id = component.texture.getObjectID();
        resources.requestLoad<Texture2D>(texture_id);
        Texture2D* texture = resources.findLoaded<Texture2D>(texture_id);
        if (texture_id.isValid() && !texture) return false;
        const ObjectHandle texture_handle = texture ? texture->getHandle() : ObjectHandle{};

        auto render_object = create_scope<DecalRenderObject>();
        render_object->setUUID(id.id);
        render_object->setWorldTransform(transform.world_matrix);
        render_object->setTexture(texture_handle);
        render_object->setTint(component.tint);
        render_object->setOpacity(component.opacity);
        render_object->setProjectionDepth(component.projection_depth);
        render_object->setNormalFade(component.normal_fade);
        render_object->setEdgeFade(component.edge_fade);
        render_object->setVisible(component.enabled);

        if (m_submitted_decals.contains(id.id)) {
            RenderCommandQueue::UpdateDecal(std::move(render_object));
        } else {
            RenderCommandQueue::AddDecal(std::move(render_object));
        }
        m_submitted_decals.insert(id.id);
        return true;
    }

    void DecalRendererRunSystem::removeDecal(const UUID& id) {
        if (m_submitted_decals.erase(id) > 0) {
            RenderCommandQueue::RemoveDecal(id);
        }
        m_transform_revisions.erase(id);
    }

    void DecalRendererRunSystem::pruneRemoved(const UnorderedSet<UUID>& active_decals) {
        for (auto it = m_submitted_decals.begin(); it != m_submitted_decals.end();) {
            if (active_decals.find(*it) == active_decals.end()) {
                const UUID id = *it;
                ++it;
                removeDecal(id);
                continue;
            }
            ++it;
        }
    }

    Bool DecalRendererRunSystem::needsSync(Entity entity) const {
        const auto& id = entity.getComponent<IDComponent>();
        const auto& transform = entity.getComponent<TransformComponent>();
        const auto& decal = entity.getComponent<DecalRendererComponent>();
        if (m_submitted_decals.find(id.id) == m_submitted_decals.end() || id.dirty || decal.dirty) {
            return true;
        }

        const auto revision_it = m_transform_revisions.find(id.id);
        if (revision_it == m_transform_revisions.end() || revision_it->second != transform.world_revision) {
            return true;
        }
        return entity.hasComponent<HierarchyComponent>() && entity.getComponent<HierarchyComponent>().dirty;
    }

} // namespace dodoe
