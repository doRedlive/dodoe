// do@Redlive

#include "renderer_decal_test_layer.h"

#include "runtime/core/context/system_context.h"
#include "runtime/core/math/math.h"
#include "runtime/function/input/input.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/render/render_view/render_view_manager.h"
#include "runtime/function/render/render_view/render_view_target.h"
#include "runtime/function/world/components.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/resource/file/file_id.h"
#include "runtime/resource/resource_manager.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace cutie {

    namespace {
        constexpr dodoe::StringView kSprayInputMap = "RendererDecalTest";
        constexpr dodoe::StringView kSprayAction = "Spray";
        constexpr dodoe::Float kSprayRange = 100.0f;
        constexpr dodoe::Float kDecalWidth = 8.0f;
        constexpr dodoe::Float kDecalHeight = 8.0f;
        constexpr dodoe::Float kProjectionDepth = 4.0f;
        constexpr dodoe::Float kSurfaceOffset = 0.01f;

        struct DecalPlacement {
            dodoe::Vector3f point{};
            dodoe::Vector3f normal{0.0f, 0.0f, 1.0f};
            dodoe::Float distance{std::numeric_limits<dodoe::Float>::max()};
        };

        dodoe::Vector3f TransformPoint(const dodoe::Matrix4f& matrix, const dodoe::Vector3f& point) {
            const dodoe::Vector4f transformed = matrix * dodoe::Vector4f(point, 1.0f);
            return dodoe::Vector3f(transformed) / transformed.w;
        }

        dodoe::Vector3f TransformDirection(const dodoe::Matrix4f& matrix, const dodoe::Vector3f& direction) {
            return dodoe::Vector3f(matrix * dodoe::Vector4f(direction, 0.0f));
        }

        bool IntersectTriangle(const dodoe::Vector3f& ray_origin, const dodoe::Vector3f& ray_direction,
                               const dodoe::Vector3f& a, const dodoe::Vector3f& b,
                               const dodoe::Vector3f& c, dodoe::Float& out_distance,
                               dodoe::Vector3f& out_barycentric) {
            constexpr dodoe::Float kEpsilon = 1e-7f;
            const dodoe::Vector3f edge1 = b - a;
            const dodoe::Vector3f edge2 = c - a;
            const dodoe::Vector3f p = dodoe::Math::Cross(ray_direction, edge2);
            const dodoe::Float determinant = dodoe::Math::Dot(edge1, p);
            if (dodoe::Math::Abs(determinant) <= kEpsilon) {
                return false;
            }

            const dodoe::Float inverse_determinant = 1.0f / determinant;
            const dodoe::Vector3f from_a = ray_origin - a;
            const dodoe::Float u = dodoe::Math::Dot(from_a, p) * inverse_determinant;
            if (u < 0.0f || u > 1.0f) {
                return false;
            }

            const dodoe::Vector3f q = dodoe::Math::Cross(from_a, edge1);
            const dodoe::Float v = dodoe::Math::Dot(ray_direction, q) * inverse_determinant;
            if (v < 0.0f || u + v > 1.0f) {
                return false;
            }

            const dodoe::Float distance = dodoe::Math::Dot(edge2, q) * inverse_determinant;
            if (distance <= 1e-5f) {
                return false;
            }

            out_distance = distance;
            out_barycentric = dodoe::Vector3f(1.0f - u - v, u, v);
            return true;
        }

        bool FindNearestMeshHit(dodoe::Scene& scene, const dodoe::Vector3f& ray_origin,
                                const dodoe::Vector3f& ray_direction, DecalPlacement& out_placement) {
            bool found = false;
            for (dodoe::Entity entity : scene.getEntities()) {
                if (!entity.activeInHierarchy() || !entity.hasComponent<dodoe::MeshRendererComponent>()) {
                    continue;
                }

                auto& mesh_component = entity.getComponent<dodoe::MeshRendererComponent>();
                if (!mesh_component.visible) {
                    continue;
                }
                dodoe::Mesh* mesh = mesh_component.mesh.get();
                if (!mesh && mesh_component.mesh.getObjectID().isValid()) {
                    mesh = dodoe::ResourceManager::Self().loadObject<dodoe::Mesh>(mesh_component.mesh.getObjectID());
                    if (mesh) {
                        mesh_component.mesh = dodoe::PPtr<dodoe::Mesh>(mesh);
                    }
                }
                if (!mesh || mesh->isSkinned()) {
                    continue;
                }

                const auto& source = mesh->getSourceData();
                if (!source || source->vertices.empty() || source->indices.empty()) {
                    continue;
                }

                const dodoe::Matrix4f& world = entity.getComponent<dodoe::TransformComponent>().world_matrix;
                const dodoe::Matrix3f normal_matrix = dodoe::Math::Transpose(dodoe::Math::Inverse(dodoe::Matrix3f(world)));
                for (dodoe::Size_t section_index = 0; section_index < source->sections.size(); ++section_index) {
                    if (mesh_component.section_index >= 0 &&
                        section_index != static_cast<dodoe::Size_t>(mesh_component.section_index)) {
                        continue;
                    }
                    const auto& section = source->sections[section_index];
                    const dodoe::Size_t index_begin = section.index_base;
                    const dodoe::Size_t index_end = std::min(
                        static_cast<dodoe::Size_t>(section.index_base) + section.index_count,
                        source->indices.size());
                    for (dodoe::Size_t index = index_begin; index + 2 < index_end; index += 3) {
                        const dodoe::Size_t vertex0 = static_cast<dodoe::Size_t>(section.vertex_base) + source->indices[index];
                        const dodoe::Size_t vertex1 = static_cast<dodoe::Size_t>(section.vertex_base) + source->indices[index + 1];
                        const dodoe::Size_t vertex2 = static_cast<dodoe::Size_t>(section.vertex_base) + source->indices[index + 2];
                        if (vertex0 >= source->vertices.size() || vertex1 >= source->vertices.size() ||
                            vertex2 >= source->vertices.size()) {
                            continue;
                        }

                        const auto& v0 = source->vertices[vertex0];
                        const auto& v1 = source->vertices[vertex1];
                        const auto& v2 = source->vertices[vertex2];
                        const dodoe::Vector3f p0 = TransformPoint(world, v0.position);
                        const dodoe::Vector3f p1 = TransformPoint(world, v1.position);
                        const dodoe::Vector3f p2 = TransformPoint(world, v2.position);
                        dodoe::Float distance = 0.0f;
                        dodoe::Vector3f barycentric{};
                        if (!IntersectTriangle(ray_origin, ray_direction, p0, p1, p2, distance, barycentric) ||
                            distance > kSprayRange || distance >= out_placement.distance) {
                            continue;
                        }

                        dodoe::Vector3f local_normal =
                            v0.normal * barycentric.x + v1.normal * barycentric.y + v2.normal * barycentric.z;
                        if (dodoe::Math::Dot(local_normal, local_normal) <= 1e-8f) {
                            local_normal = dodoe::Math::Cross(v1.position - v0.position, v2.position - v0.position);
                        }
                        dodoe::Vector3f world_normal = dodoe::Math::Normalize(normal_matrix * local_normal);
                        if (dodoe::Math::Dot(world_normal, ray_direction) > 0.0f) {
                            world_normal = -world_normal;
                        }

                        out_placement.point = ray_origin + ray_direction * distance;
                        out_placement.normal = world_normal;
                        out_placement.distance = distance;
                        found = true;
                    }
                }
            }
            return found;
        }

        bool GetActiveViewRay(dodoe::Vector3f& out_origin, dodoe::Vector3f& out_direction) {
            auto* render_system = dodoe::GetRenderSystem();
            auto* view_manager = render_system ? render_system->getViewManager() : nullptr;
            if (!view_manager) {
                return false;
            }
            for (const auto& target : view_manager->getTargets()) {
                const dodoe::ICameraProvider* camera = target ? target->getCamera() : nullptr;
                if (!camera) {
                    continue;
                }
                const dodoe::Matrix4f inverse_view = dodoe::Math::Inverse(camera->getView());
                out_origin = dodoe::Vector3f(inverse_view[3]);
                out_direction = dodoe::Math::Normalize(TransformDirection(inverse_view,
                    dodoe::Vector3f(0.0f, 0.0f, -1.0f)));
                return true;
            }
            return false;
        }
    }

    RendererDecalTestLayer::RendererDecalTestLayer(const dodoe::String& name)
        : dodoe::Layer(name) {
    }

    void RendererDecalTestLayer::attach() {
        if (dodoe::Input::RegisterActionMap(dodoe::String(kSprayInputMap), 100)) {
            m_input_map_registered = true;
            dodoe::Input::RegisterAction(kSprayInputMap, dodoe::String(kSprayAction),
                dodoe::InputActionValueType::Button);
            dodoe::Input::BindKey(kSprayInputMap, kSprayAction, dodoe::KeyCode::F);
            dodoe::Input::PushInputContext(kSprayInputMap);
        } else {
            DO_WARN("Renderer spray input map is already registered");
        }

        m_decal_texture = dodoe::ResourceManager::Self().loadObjectByPath<dodoe::Texture2D>(
            dodoe::FileID("Textures/grm.jpg"));
        if (!m_decal_texture) {
            DO_ERROR("Renderer decal test could not load engine/res/pictures/grm.jpg");
        }
    }

    void RendererDecalTestLayer::detach() {
        if (dodoe::World* world = dodoe::GetWorld()) {
            if (dodoe::Scene* scene = world->getActiveScene()) {
                for (const dodoe::UUID id : m_created_decals) {
                    dodoe::Entity decal = scene->tryGetEntityByUUID(id);
                    if (decal.valid()) {
                        scene->destroyEntity(decal);
                    }
                }
            }
        }
        m_created_decals.clear();
        m_decal_texture = nullptr;
        if (m_input_map_registered) {
            dodoe::Input::PopInputContext(kSprayInputMap);
            dodoe::Input::UnregisterActionMap(kSprayInputMap);
            m_input_map_registered = false;
        }
    }

    void RendererDecalTestLayer::updateTick(const float delta_time) {
        (void)delta_time;
        if (!dodoe::Input::WasActionPressed("RendererDecalTest/Spray")) {
            return;
        }
        if (!m_decal_texture) {
            DO_WARN("Renderer spray ignored: grm.jpg is unavailable");
            return;
        }

        dodoe::World* world = dodoe::GetWorld();
        dodoe::Scene* scene = world ? world->getActiveScene() : nullptr;
        if (!scene) {
            return;
        }

        dodoe::Vector3f ray_origin{};
        dodoe::Vector3f ray_direction{};
        if (!GetActiveViewRay(ray_origin, ray_direction)) {
            DO_WARN("Renderer spray ignored: active view camera is unavailable");
            return;
        }

        DecalPlacement placement{};
        if (!FindNearestMeshHit(*scene, ray_origin, ray_direction, placement)) {
            DO_INFO("Renderer spray missed: no mesh hit within {:.1f}m", kSprayRange);
            return;
        }

        const dodoe::Vector3f normal = placement.normal;
        const dodoe::Vector3f rotation(
            std::atan2(-normal.y, normal.z),
            std::asin(dodoe::Math::Clamp(normal.x, -1.0f, 1.0f)),
            0.0f);
        const dodoe::Vector3f rotation_degrees(
            dodoe::Math::Rad2Deg(rotation.x),
            dodoe::Math::Rad2Deg(rotation.y),
            dodoe::Math::Rad2Deg(rotation.z));

        dodoe::Entity decal_entity = scene->createEntity("RendererSprayDecal");
        auto& transform = decal_entity.getComponent<dodoe::TransformComponent>();
        transform.setPosition(placement.point + normal * kSurfaceOffset);
        transform.setRotation(rotation_degrees);
        transform.setScale(dodoe::Vector3f(kDecalWidth, kDecalHeight, 1.0f));

        auto& decal = decal_entity.addComponent<dodoe::DecalRendererComponent>();
        decal.texture = dodoe::PPtr<dodoe::Texture2D>(m_decal_texture);
        decal.projection_depth = kProjectionDepth;
        decal.normal_fade = 1.0f;
        decal.opacity = 1.0f;
        decal.enabled = true;
        decal.dirty = true;
        m_created_decals.push_back(decal_entity.uuid());
        DO_INFO("Renderer sprayed grm.jpg at {:.2f}m", placement.distance);
    }

} // namespace cutie
