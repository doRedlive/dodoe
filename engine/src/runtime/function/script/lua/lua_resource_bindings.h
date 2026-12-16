// do@Redlive

#pragma once

#if defined(DODOE_LUA_ENABLED)

#include "dopch.h"
#include "runtime/core/object/object_id.h"

#include <sol/sol.hpp>

namespace dodoe {

    class ResourceManager;

    struct LuaResourceManagerHandle {
        ResourceManager* manager{nullptr};
    };

    struct LuaResourceRefBase {
        ObjectHandle handle{};

        [[nodiscard]] bool isValid() const { return handle.isValid(); }
        [[nodiscard]] std::string getName() const;
        [[nodiscard]] std::string getTypeName() const;
    };

    template <typename T>
    struct LuaResourceRef : LuaResourceRefBase {
        LuaResourceRef() = default;
        explicit LuaResourceRef(ObjectHandle object_handle) { handle = std::move(object_handle); }

        [[nodiscard]] T* get() const { return handle.getAs<T>(); }
    };

    void RegisterLuaResourceBindings(sol::state_view lua, sol::table dodoe_api);

} // namespace dodoe

#endif
