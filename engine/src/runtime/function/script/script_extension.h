// do@Redlive

#pragma once

#include "dopch.h"

namespace dodoe {

    class ScriptExtension {
    public:
        virtual ~ScriptExtension() = default;

        virtual Bool initialize() = 0;
        virtual void shutdown() = 0;
        virtual void onRuntimeStart() = 0;
        virtual void onRuntimeUpdate(float dt) = 0;
        virtual void onRuntimeFixedUpdate(float fixed_dt) = 0;
        virtual void onRuntimeFinalize() = 0;
    };

    class ScriptExtensionHandle {
    public:
        template <typename T>
        static Scope<ScriptExtensionHandle> Create(Scope<T>&& extension) {
            static_assert(std::is_base_of_v<ScriptExtension, T>);
            T* instance = extension.release();
            return create_scope<ScriptExtensionHandle>(
                static_cast<ScriptExtension*>(instance),
                instance,
                [](void* object) {
                    Scope<T> owned(static_cast<T*>(object));
                    owned.reset();
                });
        }

        ~ScriptExtensionHandle() {
            if (m_instance && m_destroy) {
                m_destroy(m_instance);
            }
        }

        [[nodiscard]] ScriptExtension* get() const { return m_extension; }

        template <typename T>
        [[nodiscard]] T* as() const {
            return dynamic_cast<T*>(m_extension);
        }

        [[nodiscard]] Bool isEnabled() const { return m_enabled; }
        void setEnabled(Bool enabled) { m_enabled = enabled; }

        ScriptExtensionHandle(ScriptExtension* extension, void* instance, void (*destroy)(void*))
            : m_extension(extension), m_instance(instance), m_destroy(destroy) {}

    private:
        ScriptExtension* m_extension{nullptr};
        void* m_instance{nullptr};
        void (*m_destroy)(void*){nullptr};
        Bool m_enabled{false};
    };

} // namespace dodoe
