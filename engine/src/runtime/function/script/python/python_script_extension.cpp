// do@Redlive

#include "python_script_extension.h"

#include "runtime/core/project/project.h"

#ifdef DODOE_PYTHON_ENABLED
#include <pybind11/embed.h>
#include "py_bindings.h"
#endif

namespace dodoe {

#ifdef DODOE_PYTHON_ENABLED
    struct PythonScriptExtension::PythonState {
        pybind11::scoped_interpreter interpreter{};
        pybind11::dict main_script{};
    };
#endif

    PythonScriptExtension::~PythonScriptExtension() {
        shutdown();
    }

    Bool PythonScriptExtension::initialize() {
#ifdef DODOE_PYTHON_ENABLED
        if (m_state) {
            return true;
        }
        try {
            m_state = new PythonState();
            pybind11::module_::import("dodoe");
            return true;
        } catch (const std::exception& error) {
            DO_ERROR("PythonScriptExtension: failed to initialize Python: {}", error.what());
            delete m_state;
            m_state = nullptr;
            return false;
        } catch (...) {
            DO_ERROR("PythonScriptExtension: failed to initialize Python (unknown error)");
            delete m_state;
            m_state = nullptr;
            return false;
        }
#else
        DO_WARN("PythonScriptExtension: Python support is disabled at build time");
        return false;
#endif
    }

    void PythonScriptExtension::shutdown() {
#ifdef DODOE_PYTHON_ENABLED
        if (m_state) {
            {
                pybind11::gil_scoped_acquire acquire;
                m_state->main_script = pybind11::dict{};
            }
            py_bindings::Shutdown();
            delete m_state;
            m_state = nullptr;
        }
#endif
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();
    }

    void PythonScriptExtension::onRuntimeStart() {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state) {
            DO_WARN("Python runtime start skipped: interpreter is not initialized");
            return;
        }
        DO_INFO("Python runtime started; searching for project Scripts/main.py");
        loadMainScript();
        if (m_main_loaded) {
            m_main_started = invokeMainCallback("doStart");
            if (m_main_started) {
                DO_INFO("Python main.py doStart completed");
            }
        }
#endif
    }

    void PythonScriptExtension::onRuntimeUpdate(const float dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (m_main_started) invokeMainCallback("doUpdate", dt, true);
#else
        (void)dt;
#endif
    }

    void PythonScriptExtension::onRuntimeFixedUpdate(const float fixed_dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (m_main_started) invokeMainCallback("doFixedUpdate", fixed_dt, true);
#else
        (void)fixed_dt;
#endif
    }

    void PythonScriptExtension::onRuntimeFinalize() {
#ifdef DODOE_PYTHON_ENABLED
        if (m_main_started) invokeMainCallback("doFinalize");
        if (m_state) {
            pybind11::gil_scoped_acquire acquire;
            m_state->main_script = pybind11::dict{};
        }
#endif
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();
    }

    void PythonScriptExtension::loadMainScript() {
#ifdef DODOE_PYTHON_ENABLED
        pybind11::gil_scoped_acquire acquire;
        m_state->main_script = pybind11::dict{};
        m_main_loaded = false;
        m_main_started = false;
        m_failed_callbacks.clear();

        if (!Project::ActiveProject()) return;
        const FsPath path = (Project::AssetDirectory() / "Scripts" / "main.py").lexically_normal();
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || error) {
            DO_WARN("Python main.py was not found at '{}'", path.string());
            return;
        }

        try {
            m_state->main_script["dodoe"] = pybind11::module_::import("dodoe");
            pybind11::eval_file(path.string(), m_state->main_script);

            for (const char* callback_name : {"doStart", "doUpdate", "doFixedUpdate", "doFinalize"}) {
                const pybind11::str key(callback_name);
                if (!m_state->main_script.contains(key)) continue;
                const pybind11::object callback = m_state->main_script[key];
                if (!PyCallable_Check(callback.ptr())) {
                    DO_ERROR("Python main script '{}' callback '{}' must be callable", path.string(), callback_name);
                    m_state->main_script = pybind11::dict{};
                    return;
                }
            }
            m_main_loaded = true;
            DO_INFO("Python main script '{}' loaded", path.string());
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python main script '{}' failed to load: {}", path.string(), script_error.what());
        } catch (const std::exception& script_error) {
            DO_ERROR("Python main script '{}' failed to load: {}", path.string(), script_error.what());
        }
#endif
    }

    Bool PythonScriptExtension::invokeMainCallback(const char* callback_name, const float dt, const bool pass_dt) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state || !m_main_loaded || m_failed_callbacks.find(callback_name) != m_failed_callbacks.end()) {
            return false;
        }

        try {
            pybind11::gil_scoped_acquire acquire;
            const pybind11::str key(callback_name);
            if (!m_state->main_script.contains(key)) return true;

            const pybind11::object callback = m_state->main_script[key];
            if (!PyCallable_Check(callback.ptr())) return false;
            if (pass_dt) callback(dt);
            else callback();
            return true;
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python main callback '{}' failed:\n{}", callback_name, script_error.what());
            m_failed_callbacks.emplace(callback_name);
            return false;
        } catch (const std::exception& script_error) {
            DO_ERROR("Python main callback '{}' failed: {}", callback_name, script_error.what());
            m_failed_callbacks.emplace(callback_name);
            return false;
        }
#else
        (void)callback_name;
        (void)dt;
        (void)pass_dt;
        return false;
#endif
    }

    Bool PythonScriptExtension::executeFile(const FsPath& path) {
#ifdef DODOE_PYTHON_ENABLED
        if (!m_state) {
            DO_ERROR("PythonScriptExtension::executeFile: interpreter is not initialized");
            return false;
        }
        try {
            pybind11::gil_scoped_acquire acquire;
            pybind11::eval_file(path.string(), pybind11::globals());
            return true;
        } catch (const pybind11::error_already_set& script_error) {
            DO_ERROR("Python tool script '{}' failed: {}", path.string(), script_error.what());
            return false;
        } catch (const std::exception& script_error) {
            DO_ERROR("Python tool script '{}' failed: {}", path.string(), script_error.what());
            return false;
        }
#else
        (void)path;
        return false;
#endif
    }

} // namespace dodoe
