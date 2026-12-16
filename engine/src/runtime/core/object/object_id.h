// do@Redlive

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

#include "runtime/core/utils/uuid.h"

namespace dodoe {

    struct ObjectID {
        UUID asset_id{0};
        UInt32 local_id{0};

        [[nodiscard]] Bool isValid() const { return asset_id.isValid(); }

        Bool operator==(const ObjectID& other) const {
            return asset_id == other.asset_id && local_id == other.local_id;
        }
        Bool operator!=(const ObjectID& other) const {
            return !(*this == other);
        }
    };

    class Object;

    struct ObjectHandleState {
        std::atomic<Object*> object{nullptr};
        InstanceID id{0};
        UInt32 generation{0};
    };

    struct ObjectHandle {
        InstanceID id{0};
        UInt32 generation{0};

        ObjectHandle() = default;
        DODOE_API ObjectHandle(InstanceID in_id, UInt32 in_generation);
        ObjectHandle(InstanceID in_id, UInt32 in_generation,
                     std::shared_ptr<ObjectHandleState> state)
            : id(in_id), generation(in_generation), m_state(std::move(state)) {}

        [[nodiscard]] DODOE_API Object* get() const;
        template<typename T>
        [[nodiscard]] T* getAs() const;
        [[nodiscard]] Bool isValid() const { return get() != nullptr; }
        [[nodiscard]] Bool isAssigned() const { return id != 0; }

        Bool operator==(const ObjectHandle& other) const {
            return id == other.id && generation == other.generation;
        }
        Bool operator!=(const ObjectHandle& other) const {
            return !(*this == other);
        }

    private:
        std::shared_ptr<ObjectHandleState> m_state{};
        friend class Object;
    };

} // dodoe

template<>
struct std::hash<dodoe::ObjectID> {
    std::size_t operator()(const dodoe::ObjectID& id) const noexcept {
        const std::uint64_t v = static_cast<std::uint64_t>(id.asset_id) ^ (static_cast<std::uint64_t>(id.local_id) << 32);
        return static_cast<std::size_t>(v);
    }
};
