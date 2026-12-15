// do@Redlive

#pragma once

#include "dopch.h"

#include "system.h"
#include "../components.h"

namespace dodoe {

    class DecalRendererRunSystem : public System {
        UnorderedSet<UUID> m_submitted_decals{};
        UnorderedMap<UUID, UInt32> m_transform_revisions{};

    public:
        [[nodiscard]] SystemAccess getAccess() const override;
        void update(Registry& reg, Float dt) override;
        void finalize(Registry& reg) override;

    private:
        Bool syncDecal(Entity entity);
        void removeDecal(const UUID& id);
        void pruneRemoved(const UnorderedSet<UUID>& active_decals);
        [[nodiscard]] Bool needsSync(Entity entity) const;
    };

} // namespace dodoe
