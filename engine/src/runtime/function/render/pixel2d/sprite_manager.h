// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/render/pixel2d/sprite.h"

namespace dodoe {

    struct SpriteMeta;

    class DODOE_API SpriteManager {
    private:
        static constexpr UInt32 kFallbackObjectLocalId = 4u;
        static Scope<Sprite> s_fallback;
        static UnorderedMap<InstanceID, Scope<Sprite>> s_sprite_manager;
        static UnorderedMap<ObjectID, Sprite*> s_sprite_by_ref;

        static void CreateFallback();

    public:
        static void Initialize();
        [[nodiscard]] static Sprite* Create(const ObjectID& id, const SpriteMeta& sprite_meta);
        [[nodiscard]] static Sprite* GetFallback();
        static void Shutdown();
    };

} // dodoe
