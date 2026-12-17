#include "foliage_renderer_run_sys.h"

#include "runtime/core/context/system_context.h"
#include "runtime/function/render/render_command_queue.h"
#include "runtime/function/render/render_pipeline/renderer.h"
#include "runtime/function/render/render_scene/foliage_render_object.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/resource/resource_manager.h"

#include "runtime/core/math/math.h"

namespace dodoe {

    FoliageRendererRunSystem::~FoliageRendererRunSystem() = default;

    SystemAccess FoliageRendererRunSystem::getAccess() const {
        return SystemAccessBuilder{}
            .readsComponents<TransformComponent, ActiveComponent>()
            .writesComponents<IDComponent, FoliageRendererComponent, HierarchyComponent>()
            .build();
    }

    void FoliageRendererRunSystem::update(Registry& reg, float dt) {
        (void)dt;
        if (!GetRenderSystem()) { return; }

        auto foliage_view = reg.view<IDComponent, TransformComponent, FoliageRendererComponent>();
        UnorderedSet<UUID> active_objects{};

        for (auto entity : foliage_view) {
            if (!entity.activeInHierarchy()) {
                continue;
            }
            auto& id = entity.getComponent<IDComponent>();
            auto& transform = entity.getComponent<TransformComponent>();
            auto& foliage = entity.getComponent<FoliageRendererComponent>();
            active_objects.insert(id.id);

            const Bool needs_sync = needsObjectSync(entity);
            const Bool sync_completed = syncFoliageRenderer(entity);
            if (needs_sync && !sync_completed) continue;
            m_transform_revisions[id.id] = transform.world_revision;

            if (entity.hasComponent<HierarchyComponent>()) {
                entity.getComponent<HierarchyComponent>().dirty = false;
            }
            id.dirty = false;
            foliage.dirty = false;
        }

        pruneRemovedObjects(active_objects);
    }

    bool FoliageRendererRunSystem::syncFoliageRenderer(Entity entity) {
        auto& id = entity.getComponent<IDComponent>();
        auto& transform = entity.getComponent<TransformComponent>();
        auto& foliage = entity.getComponent<FoliageRendererComponent>();

        if (!needsObjectSync(entity)) {
            return false;
        }

        auto& resources = ResourceManager::Self();
        const ObjectID mesh_id = foliage.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            RenderCommandQueue::RemovePrimitive(id.id);
            m_submitted_objects.erase(id.id);
            m_submitted_meshes.erase(id.id);
            return true;
        }
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* resolved = resources.findLoaded<Mesh>(mesh_id);
        if (!resolved) return false;
        const ObjectHandle mesh_handle = resolved->getHandle();
        for (const auto& material_ref : foliage.override_materials) {
            const ObjectID material_id = material_ref.getObjectID();
            if (!material_id.isValid()) continue;
            resources.requestLoad<Material>(material_id);
            if (!resources.findLoaded<Material>(material_id)) return false;
        }

        auto render_object = buildRenderObject(foliage, resolved);
        render_object->setUUID(id.id);
        render_object->setWorldTransform(buildWorldMatrix(transform));
        RenderCommandQueue::AddPrimitive(std::move(render_object));
        m_submitted_objects.insert(id.id);
        m_submitted_meshes[id.id] = mesh_handle;
        return true;
    }

    void FoliageRendererRunSystem::pruneRemovedObjects(const UnorderedSet<UUID>& active_objects) {
        for (auto it = m_submitted_objects.begin(); it != m_submitted_objects.end();) {
            if (!active_objects.contains(*it)) {
                RenderCommandQueue::RemovePrimitive(*it);
                m_transform_revisions.erase(*it);
                m_submitted_meshes.erase(*it);
                it = m_submitted_objects.erase(it);
                continue;
            }
            ++it;
        }
    }

    bool FoliageRendererRunSystem::needsObjectSync(Entity entity) const {
        const auto& id = entity.getComponent<IDComponent>();
        const auto& transform = entity.getComponent<TransformComponent>();
        const auto& foliage = entity.getComponent<FoliageRendererComponent>();
        const bool hierarchy_dirty = entity.hasComponent<HierarchyComponent>() && entity.getComponent<HierarchyComponent>().dirty;

        auto& resources = ResourceManager::Self();
        const ObjectID mesh_id = foliage.mesh.getObjectID();
        if (!mesh_id.isValid()) {
            return m_submitted_objects.contains(id.id) || id.dirty || foliage.dirty;
        }
        resources.requestLoad<Mesh>(mesh_id);
        Mesh* loaded_mesh = resources.findLoaded<Mesh>(mesh_id);
        const ObjectHandle mesh_handle = loaded_mesh ? loaded_mesh->getHandle() : ObjectHandle{};
        const auto submitted_mesh = m_submitted_meshes.find(id.id);
        const auto revision_it = m_transform_revisions.find(id.id);
        const bool transform_changed = revision_it == m_transform_revisions.end() ||
            revision_it->second != transform.world_revision;
        if (mesh_id.isValid()) {
            for (const auto& material_ref : foliage.override_materials) {
                const ObjectID material_id = material_ref.getObjectID();
                if (!material_id.isValid()) continue;
                resources.requestLoad<Material>(material_id);
                if (!resources.findLoaded<Material>(material_id)) return true;
            }
        }
        return !m_submitted_objects.contains(id.id) ||
            submitted_mesh == m_submitted_meshes.end() ||
            submitted_mesh->second != mesh_handle ||
            transform_changed ||
            hierarchy_dirty ||
            id.dirty ||
            foliage.dirty;
    }

    namespace {

        FoliageRenderType buildFoliageType(const FoliageRendererComponent& component, const Mesh* resolved_mesh) {
            FoliageRenderType foliage_type{};
            foliage_type.mesh = resolved_mesh;
            foliage_type.override_materials.clear();
            foliage_type.override_materials.reserve(component.override_materials.size());
            for (const auto& override_material : component.override_materials) {
                const auto* material = ResourceManager::Self().findLoaded<Material>(override_material.getObjectID());
                foliage_type.override_materials.push_back(material ? material->getHandle() : ObjectHandle{});
            }
            foliage_type.mobility = component.mobility;
            foliage_type.visible = component.visible;
            foliage_type.cast_shadow = component.cast_shadow;
            foliage_type.instance_bounds_extent = component.instance_bounds_extent;
            return foliage_type;
        }

        DynamicArray<FoliageRenderInstanceData> buildInstanceData(const FoliageRendererComponent& component) {
            DynamicArray<FoliageRenderInstanceData> instances{};
            instances.reserve(component.instances.size());
            for (const auto& instance : component.instances) {
                FoliageRenderInstanceData render_instance{};
                render_instance.position = instance.position;
                render_instance.rotation = instance.rotation;
                render_instance.scale = instance.scale;
                render_instance.color_tint = Vector4f(instance.color_tint.r, instance.color_tint.g, instance.color_tint.b, instance.color_tint.a);
                render_instance.wind_phase = instance.wind_phase;
                render_instance.variation = instance.variation;
                instances.push_back(render_instance);
            }
            return instances;
        }

    } // namespace

    Scope<PrimitiveRenderObject> FoliageRendererRunSystem::buildRenderObject(const FoliageRendererComponent& component, const Mesh* resolved_mesh) {
        auto render_object = create_scope<FoliageRenderObject>();
        render_object->applyType(buildFoliageType(component, resolved_mesh));
        render_object->setInstances(buildInstanceData(component));
        return render_object;
    }

    Matrix4f FoliageRendererRunSystem::buildWorldMatrix(const TransformComponent& transform) {
        return transform.world_matrix;
    }

} // dodoe
