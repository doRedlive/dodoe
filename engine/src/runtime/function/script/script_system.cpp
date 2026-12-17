// do@Redlive

#include "script_system.h"

#include "script_engine.h"
#include "script_glue.h"
#include "script_runtime.h"
#include "lua/lua_script_extension.h"
#include "python/python_script_extension.h"

namespace dodoe {

    ScriptSystem::~ScriptSystem() = default;

    Bool ScriptSystem::executePythonFile(const FsPath& path) {
        if (ScriptExtensionHandle* extension = findExtensionHandle<PythonScriptExtension>()) {
            if (extension->isEnabled()) {
                return extension->as<PythonScriptExtension>()->executeFile(path);
            }
        }
        DO_ERROR("ScriptSystem::executePythonFile: Python extension is not available for '{}'", path.string());
        return false;
    }

    Bool ScriptSystem::executeLuaFile(const FsPath& path) {
        if (ScriptExtensionHandle* extension = findExtensionHandle<LuaScriptExtension>()) {
            if (extension->isEnabled()) {
                return extension->as<LuaScriptExtension>()->executeFile(path);
            }
        }
        DO_ERROR("ScriptSystem::executeLuaFile: Lua extension is not available for '{}'", path.string());
        return false;
    }

    bool ScriptSystem::listToolActions(DynamicArray<String>& out_actions) {
        return m_script_runtime && m_script_runtime->listToolActions(out_actions);
    }

    bool ScriptSystem::invokeToolAction(const String& action_name, String& out_error) {
        return m_script_runtime && m_script_runtime->invokeToolAction(action_name, out_error);
    }

    Bool ScriptSystem::registerOwnedExtension(Scope<ScriptExtensionHandle>&& extension) {
        if (!extension || !extension->get()) {
            return false;
        }
        ScriptExtension* instance = extension->get();
        if (!instance->initialize()) {
            return false;
        }
        if (m_runtime_started) {
            instance->onRuntimeStart();
        }
        extension->setEnabled(true);
        m_extensions.push_back(std::move(extension));
        return true;
    }

    Bool ScriptSystem::setOwnedExtensionEnabled(ScriptExtensionHandle* extension, Bool enabled) {
        if (!extension) {
            return false;
        }
        for (const Scope<ScriptExtensionHandle>& registered : m_extensions) {
            if (registered.get() != extension) {
                continue;
            }
            if (extension->isEnabled() == enabled) {
                return true;
            }
            ScriptExtension* instance = extension->get();
            if (enabled) {
                if (!instance->initialize()) {
                    return false;
                }
                if (m_runtime_started) {
                    instance->onRuntimeStart();
                }
            } else {
                if (m_runtime_started) {
                    instance->onRuntimeFinalize();
                }
                instance->shutdown();
            }
            extension->setEnabled(enabled);
            return true;
        }
        return false;
    }

    void ScriptSystem::unregisterOwnedExtension(ScriptExtensionHandle* extension) {
        for (Size_t i = 0; i < m_extensions.size(); ++i) {
            if (m_extensions[i].get() != extension) {
                continue;
            }
            if (extension->isEnabled()) {
                if (m_runtime_started) {
                    extension->get()->onRuntimeFinalize();
                }
                extension->get()->shutdown();
            }
            m_extensions.erase(m_extensions.begin() + i);
            return;
        }
    }

    void ScriptSystem::onRuntimeStart() {
        if (m_runtime_started) return;
        m_runtime_started = true;
        if (m_script_runtime) {
            m_script_runtime->onRuntimeStart();
        }
        for (const Scope<ScriptExtensionHandle>& extension : m_extensions) {
            if (extension->isEnabled()) extension->get()->onRuntimeStart();
        }
    }

    void ScriptSystem::onRuntimeUpdate(const float dt) {
        if (m_script_runtime) {
            m_script_runtime->onRuntimeUpdate();
        }
        for (const Scope<ScriptExtensionHandle>& extension : m_extensions) {
            if (extension->isEnabled()) extension->get()->onRuntimeUpdate(dt);
        }
    }

    void ScriptSystem::onRuntimeFixedUpdate(const float fixed_dt) {
        if (m_script_runtime) {
            m_script_runtime->onRuntimeFixedUpdate();
        }
        for (const Scope<ScriptExtensionHandle>& extension : m_extensions) {
            if (extension->isEnabled()) extension->get()->onRuntimeFixedUpdate(fixed_dt);
        }
    }

    void ScriptSystem::onRuntimeFinalize() {
        if (!m_runtime_started) return;
        if (m_script_runtime) {
            m_script_runtime->onRuntimeFinalize();
        }
        for (const Scope<ScriptExtensionHandle>& extension : m_extensions) {
            if (extension->isEnabled()) extension->get()->onRuntimeFinalize();
        }
        m_runtime_started = false;
    }

    Bool ScriptSystem::reloadScripts() {
        DO_PROFILE_SCOPE_CATEGORY("ScriptSystem::reloadScripts", "script");
        if (!m_script_engine->onScriptSourcesChanged()) {
            DO_ERROR("Scripts sources don't changed");
            return false;
        }
        if (!m_script_engine->buildAppAssembly()) {
            DO_ERROR("Build App Assembly failed");
            return false;
        }
        return reloadBuiltAssembly();
    }

    Bool ScriptSystem::reloadBuiltAssembly() {
        m_script_runtime->snapshotFields();
        m_script_runtime->clearRuntimeState();
        m_script_engine->unloadAppAssembly();

        if (!m_script_engine->loadAppAssembly()) {
            DO_ERROR("load app assembly failed");
            return false;
        }
        ScriptGlue::Register();

        m_script_runtime->reloadAssemblyClasses();
        m_script_runtime->restoreFields();
        m_script_engine->commitScriptFingerprint();
        return true;
    }

    Bool ScriptSystem::initialize(const ScriptSystemCreateInfo& create_info) {
        DO_PROFILE_SCOPE_CATEGORY("ScriptSystem::initialize", "startup");
        m_script_engine = ScriptEngine::Create({});
        if (!m_script_engine) {
            DO_ASSERT(false, "ScriptEngine initialize failed!");
            return false;
        }
        m_script_runtime = ScriptRuntime::Create({m_script_engine.get()});
        if (!m_script_runtime) {
            DO_ASSERT(false, "ScriptRuntime initialize failed!");
            return false;
        }
        ScriptGlue::Initialize(m_script_engine.get());
        ScriptGlue::Register();

        m_script_runtime->reloadAssemblyClasses();

#if defined(DODOE_LUA_ENABLED)
        if (!registerExtension<LuaScriptExtension>()) {
            DO_ERROR("Lua extension initialization failed; C# scripting remains available");
        }
#endif

#if defined(DODOE_PYTHON_ENABLED)
        if (!registerExtension<PythonScriptExtension>()) {
            DO_ERROR("Python extension initialization failed; C# scripting remains available");
        }
#endif

        return true;
    }

    void ScriptSystem::shutdown() {
        DO_PROFILE_SCOPE_CATEGORY("ScriptSystem::shutdown", "shutdown");
        if (m_runtime_started) {
            onRuntimeFinalize();
        }
        while (!m_extensions.empty()) {
            unregisterOwnedExtension(m_extensions.back().get());
        }

        ScriptGlue::Shutdown();
        ScriptRuntime::Destroy(m_script_runtime);
        ScriptEngine::Destroy(m_script_engine);
    }

} // dodoe
