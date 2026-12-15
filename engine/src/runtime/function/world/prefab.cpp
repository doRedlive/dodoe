// do@Redlive

#include "prefab.h"

#include "runtime/core/utils/common.h"
#include "runtime/resource/asset/types/prefab_asset.h"

namespace dodoe {

    namespace {

        UnorderedMap<InstanceID, Scope<Prefab>> s_prefab_cache{};

    }

    Prefab* Prefab::Create(const ObjectID& id, const PrefabAsset& asset) {
        DO_PROFILE_SCOPE_CATEGORY("Prefab::Create", "asset");
        if (!id.isValid()) {
            DO_ERROR("Prefab::Create: invalid object reference");
            return nullptr;
        }

        auto prefab = create_scope<Prefab>(id);
        Prefab* raw = prefab.get();
        raw->setName(asset.getName());
        raw->setSceneRes(asset.getSceneRes());
        s_prefab_cache.emplace(raw->getInstanceID(), std::move(prefab));
        return raw;
    }

    void Prefab::Shutdown() {
        s_prefab_cache.clear();
    }

} // dodoe
