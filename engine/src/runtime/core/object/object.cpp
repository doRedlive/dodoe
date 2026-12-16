// do@Redlive

#include "object.h"
#include "runtime/core/log/log_system.h"
#include "runtime/core/utils/uuid.h"

namespace dodoe {

    UnorderedMap<InstanceID, Object*> Object::s_instance_map{};
    UnorderedMap<ObjectID, InstanceID> Object::s_ref_to_instance{};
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
        const auto it = s_ref_to_instance.find(id);
        if (it != s_ref_to_instance.end()) {
            return it->second;
        }
        return 0;
    }

    InstanceID Object::AllocateInstanceID(Object* obj) {
        const auto it = s_ref_to_instance.find(obj->m_id);
        if (it != s_ref_to_instance.end()) {
            DO_ERROR("Object::AllocateInstanceID: duplicate ObjectID (asset_id={}, local_id={})",
                static_cast<UInt64>(obj->m_id.asset_id), obj->m_id.local_id);
            obj->m_instance_id = 0;
            obj->m_generation = 0;
            obj->m_handle_state.reset();
            obj->m_registered = false;
            return 0;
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
        s_ref_to_instance[obj->m_id] = id;
        return id;
    }

    void Object::ReleaseInstanceID(const InstanceID id) {
        const auto it = s_instance_map.find(id);
        if (it != s_instance_map.end()) {
            if (it->second->m_handle_state) {
                it->second->m_handle_state->object.store(nullptr, std::memory_order_release);
            }
            s_ref_to_instance.erase(it->second->m_id);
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
