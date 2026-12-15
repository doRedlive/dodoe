// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/render/pixel2d/sprite.h"

namespace dodoe {

    struct SpriteMeta;

    class DODOE_API SpriteManager {
    public:
        static void Initialize();
        [[nodiscard]] static Sprite* Create(const ObjectID& id, const SpriteMeta& sprite_meta);
        [[nodiscard]] static Sprite* GetFallback();
        static void Shutdown();
    };

} // dodoe
