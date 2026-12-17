// do@Redlive

#pragma once

#include "dopch.h"

#include "texture.h"

namespace dodoe {

    class GfxTextureManager;
    class ResourceManager;
    class TextureAsset;
    class CubemapAsset;
    struct ResourceCommand;

    struct TextureManagerCreateInfo {
        GfxTextureManager* gfx_texture_manager{nullptr};
    };

    class TextureManager : public Managed<TextureManager, TextureManagerCreateInfo> {
        friend class Managed<TextureManager, TextureManagerCreateInfo>;
        friend class ResourceManager;

        Scope<Texture2D> m_fallback_texture2d{};
        Scope<TextureCubemap> m_fallback_cubemap{};
        Scope<Texture2D> m_brdf_lut{};
        UnorderedMap<InstanceID, Scope<Texture2D>> m_texture2d_cache{};
        UnorderedMap<InstanceID, Scope<TextureCubemap>> m_cubemap_cache{};
        GfxTextureManager* m_gpu_texture_manager{nullptr};
        UInt32 m_next_texture_slot{0};

        Bool initialize(const TextureManagerCreateInfo& info);
        void shutdown();

        Bool createFallbackTexture();
        Bool createBrdfLookupTexture();
        Bool prepareCubemapTexture(const CubemapAsset& asset, ResourceCommand& cmd,
                                   Int32& out_face_size, Vector4f out_irradiance_sh[9]);
        static void AppendTextureUpload(ResourceCommand& cmd, UInt32 mip_level, UInt32 array_slice,
                                        Size_t row_pitch, const void* data, Size_t data_size);
        [[nodiscard]] Texture2D* createTexture2D(const ObjectID& id, const TextureAsset& asset);
        [[nodiscard]] TextureCubemap* createTextureCubemap(const ObjectID& id, const CubemapAsset& asset);

    public:
        [[nodiscard]] UInt32 resolveAtlasIndex(const Texture2D* texture) const;
        [[nodiscard]] Texture2D* getFallbackTexture2D() const;
        [[nodiscard]] TextureCubemap* getFallbackCubemap() const;
        [[nodiscard]] Texture2D* getBrdfLut() const;
    };

} // dodoe
