// do@Redlive

#include "object.h"
#include "runtime/core/utils/uuid.h"

namespace dodoe {

    UnorderedMap<InstanceID, Object*> Object::s_instance_map{};
    UnorderedMap<UInt64, InstanceID> Object::s_ref_to_instance{};
    UnorderedMap<InstanceID, UInt32> Object::s_generations{};
    InstanceID Object::s_next_instance_id{1};

    Object::Object(const ObjectID& id)
        : m_id(id) {
        AllocateInstanceID(this);
    }

    ObjectHandle::ObjectHandle(const InstanceID in_id, const UInt32 in_generation)
        : id(in_id), generation(in_generation) {
        if (Object* object = Object::FindObjectFromHandle(*this)) {
            m_state = object->m_handle_state;
        }
    }

    Object* ObjectHandle::get() const {
        if (m_state && m_state->id == id && m_state->generation == generation) {
            if (Object* object = m_state->object.load(std::memory_order_acquire)) {
                return object;
            }
        }
        return Object::FindObjectFromHandle(*this);
    }

    UInt64 Object::makeKey(const ObjectID& id) {
        return static_cast<UInt64>(id.asset_id) ^ (static_cast<UInt64>(id.local_id) << 32);
    }

    Object* Object::FindObjectFromInstanceID(const InstanceID id) {
        const auto it = s_instance_map.find(id);
        if (it == s_instance_map.end()) {
            return nullptr;
        }
        if (it->second->m_handle_state &&
            it->second->m_handle_state->object.load(std::memory_order_acquire) != it->second) {
            return nullptr;
        }
        return it->second;
    }

    Object* Object::FindObjectFromHandle(const ObjectHandle& handle) {
        if (!handle.isAssigned()) {
            return nullptr;
        }
        const auto object_it = s_instance_map.find(handle.id);
        if (object_it == s_instance_map.end()) {
            return nullptr;
        }
        const auto generation_it = s_generations.find(handle.id);
        if (generation_it == s_generations.end() || generation_it->second != handle.generation) {
            return nullptr;
        }
        Object* object = object_it->second;
        if (!object->m_handle_state ||
            object->m_handle_state->id != handle.id ||
            object->m_handle_state->generation != handle.generation ||
            object->m_handle_state->object.load(std::memory_order_acquire) != object) {
            return nullptr;
        }
        return object;
    }

    InstanceID Object::FindInstanceID(const ObjectID& id) {
        const UInt64 key = makeKey(id);
        const auto it = s_ref_to_instance.find(key);
        if (it != s_ref_to_instance.end()) {
            return it->second;
        }
        return 0;
    }

    InstanceID Object::AllocateInstanceID(Object* obj) {
        const UInt64 key = makeKey(obj->m_id);
        const auto it = s_ref_to_instance.find(key);
        if (it != s_ref_to_instance.end()) {
            obj->m_instance_id = it->second;
            const auto gen_it = s_generations.find(it->second);
            obj->m_generation = gen_it != s_generations.end() ? gen_it->second : 1;
            const auto object_it = s_instance_map.find(it->second);
            if (object_it != s_instance_map.end()) {
                obj->m_handle_state = object_it->second->m_handle_state;
            }
            return it->second;
        }

        const InstanceID id = s_next_instance_id++;
        obj->m_instance_id = id;
        obj->m_generation = 1;
        obj->m_handle_state = std::make_shared<ObjectHandleState>();
        obj->m_handle_state->id = id;
        obj->m_handle_state->generation = obj->m_generation;
        obj->m_handle_state->object.store(obj, std::memory_order_release);
        obj->m_registered = true;
        s_instance_map[id] = obj;
        s_generations[id] = obj->m_generation;
        s_ref_to_instance[key] = id;
        return id;
    }

    void Object::ReleaseInstanceID(const InstanceID id) {
        const auto it = s_instance_map.find(id);
        if (it != s_instance_map.end()) {
            if (it->second->m_handle_state) {
                it->second->m_handle_state->object.store(nullptr, std::memory_order_release);
            }
            s_ref_to_instance.erase(makeKey(it->second->m_id));
            auto gen_it = s_generations.find(id);
            if (gen_it != s_generations.end()) {
                gen_it->second += 1;
            }
            s_instance_map.erase(id);
        }
    }

    Bool Object::isAlive(const InstanceID id, const UInt32 generation) {
        const auto it = s_instance_map.find(id);
        if (it == s_instance_map.end()) {
            return false;
        }
        const auto gen_it = s_generations.find(id);
        if (gen_it == s_generations.end() || gen_it->second != generation) {
            return false;
        }
        const Object* object = it->second;
        return object->m_handle_state &&
            object->m_handle_state->object.load(std::memory_order_acquire) == object;
    }

    Object::~Object() {
        if (m_registered) {
            ReleaseInstanceID(m_instance_id);
            m_registered = false;
            m_instance_id = 0;
        }
    }

} // namespace dodoe
