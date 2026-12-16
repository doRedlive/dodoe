// do@Redlive

#pragma once

#include "dopch.h"

#include "script_engine.h"
#include "script_extension.h"
#include "script_runtime.h"
#include "tooling/tool_interpreter.h"

namespace dodoe {

    class LuaScriptExtension;

    struct ScriptSystemCreateInfo {

    };

    class ScriptSystem : public Managed<ScriptSystem, ScriptSystemCreateInfo> {
        friend class Managed<ScriptSystem, ScriptSystemCreateInfo>;
        Scope<ScriptEngine> m_script_engine;
        Scope<ScriptRuntime> m_script_runtime;
        Scope<ToolInterpreter> m_tool_interp;
        DynamicArray<Scope<ScriptExtensionHandle>> m_extensions;
        Bool m_runtime_started{false};

    public:
        ~ScriptSystem();

        [[nodiscard]] ScriptEngine* getScriptEngine() const { return m_script_engine.get(); }
        [[nodiscard]] ScriptRuntime* getScriptRuntime() const { return m_script_runtime.get(); }

        template <typename T>
        Bool registerExtension() {
            static_assert(std::is_base_of_v<ScriptExtension, T>);
            static_assert(std::is_default_constructible_v<T>);
            if (findExtensionHandle<T>()) {
                return false;
            }
            return registerOwnedExtension(ScriptExtensionHandle::Create(create_scope<T>()));
        }

        template <typename T>
        Bool setExtensionEnabled(Bool enabled) {
            static_assert(std::is_base_of_v<ScriptExtension, T>);
            ScriptExtensionHandle* extension = findExtensionHandle<T>();
            return extension && setOwnedExtensionEnabled(extension, enabled);
        }

        template <typename T>
        void unregisterExtension() {
            static_assert(std::is_base_of_v<ScriptExtension, T>);
            if (ScriptExtensionHandle* extension = findExtensionHandle<T>()) {
                unregisterOwnedExtension(extension);
            }
        }

        void onRuntimeStart();
        void onRuntimeUpdate(float dt);
        void onRuntimeFixedUpdate(float fixed_dt);
        void onRuntimeFinalize();

        Bool reloadScripts();
        Bool DODOE_API reloadBuiltAssembly();

        bool DODOE_API listToolActions(DynamicArray<String>& out_actions);
        bool DODOE_API invokeToolAction(const String& action_name, String& out_error);

        [[nodiscard]] Bool DODOE_API Execute(const FsPath& path);
        [[nodiscard]] Bool DODOE_API executeLuaFile(const FsPath& path);

    private:
        template <typename T>
        ScriptExtensionHandle* findExtensionHandle() const {
            for (const Scope<ScriptExtensionHandle>& extension : m_extensions) {
                if (extension->as<T>()) {
                    return extension.get();
                }
            }
            return nullptr;
        }

        Bool DODOE_API registerOwnedExtension(Scope<ScriptExtensionHandle>&& extension);
        Bool DODOE_API setOwnedExtensionEnabled(ScriptExtensionHandle* extension, Bool enabled);
        void DODOE_API unregisterOwnedExtension(ScriptExtensionHandle* extension);
        Bool initialize(const ScriptSystemCreateInfo& create_info);
        void shutdown();
    };

} // dodoe
