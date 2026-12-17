// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/graphics/gfx.h"
#include "runtime/function/render/render_settings.h"
#include "runtime/function/render/texture/texture.h"
#include "render_scene/primitive_render_object.h"
#include "render_scene/sprite_render_object.h"
#include "render_scene/decal_render_object.h"
#include "render_scene/light_scene_info.h"
#include "render_scene/ui_scene_info.h"

#include <limits>

#if defined(DODOE_DEBUG_ENABLED) && defined(DODOE_IMGUI_ENABLED)
#include "runtime/function/ui/imgui/imgui_builder.h"
#endif

namespace dodoe {

    class RenderViewTarget;

    enum class SceneCommandType : UInt8 {
        None = 0,
        AddPrimitive,
        RemovePrimitive,
        UpdatePrimitiveTransform,
        UpdatePrimitiveMaterials,
        AddLight,
        RemoveLight,
        UpdateLightTransform,
        AddSprite,
        RemoveSprite,
        UpdateSpriteTransform,
        AddDecal,
        UpdateDecal,
        RemoveDecal,
        SubmitUIBatch,
        UpdateSkinning,
    };

    struct SceneCommand {
        SceneCommandType type{SceneCommandType::None};
        UUID id{};
        Matrix4f transform{1.0f};
        Scope<PrimitiveRenderObject> primitive{};
        LightSceneInfo light{};
        Scope<SpriteRenderObject> sprite{};
        Scope<DecalRenderObject> decal{};
        DynamicArray<UISceneInfo> ui_scene_infos{};
        DynamicArray<Matrix4f> skinning_matrices{};
    };

    enum class ResourceCommandType : UInt8 {
        None = 0,
        CreateTexture,
        CreateBuffer,
    };

    struct TextureSubresourceUpload {
        UInt32 mip_level{0};
        UInt32 array_slice{0};
        Size_t row_pitch{0};
        Size_t data_offset{0};
        Size_t data_size{0};
    };

    struct ResourceCommand {
        ResourceCommandType type{ResourceCommandType::None};
        InstanceID texture_id{0};
        UInt32 texture_slot{(std::numeric_limits<UInt32>::max)()};
        Bool texture_is_cubemap{false};
        GfxTextureDesc texture_desc{};
        DynamicArray<TextureSubresourceUpload> texture_uploads{};
        GfxBufferHandle buffer{};
        GfxBufferDesc buffer_desc{};
        DynamicArray<UInt8> resource_data{};
    };

    struct RenderPathCommand {
        Bool valid{false};
        Bool baseline{false};
        RenderingPipelineType pipeline{RenderingPipelineType::None};
    };

    struct FrameCommandTargetView {
        RenderViewTarget* target{nullptr};
        Matrix4f view{1.0f};
        Matrix4f proj{1.0f};
        Vector4f background{0.0f, 0.0f, 0.0f, 1.0f};
        Bool show_editor{false};
    };

    struct FrameCommand {
        Float frame_time{0.0f};
        Float frame_delta{0.0f};
        Vector2i window_size{1, 1};
        Vector2i pixel_size{1, 1};
        DynamicArray<FrameCommandTargetView> targets{};
    };

    struct RenderFramePacket {
        FrameCommand frame{};
        RenderPathCommand render_path{};
        DynamicArray<ResourceCommand> resource_commands{};
        DynamicArray<SceneCommand> scene_commands{};
#if defined(DODOE_DEBUG_ENABLED) && defined(DODOE_IMGUI_ENABLED)
        ImGuiRenderPacket imgui{};
        DynamicArray<ImGuiViewportPacket> viewport_packets{};
#endif
    };

} // dodoe
