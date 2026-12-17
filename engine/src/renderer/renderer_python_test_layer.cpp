// do@Redlive

#include "renderer_python_test.layer.h"

#include "runtime/core/application.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/script/script_system.h"

namespace cutie {
    RendererPythonTestLayer::RendererPythonTestLayer(const dodoe::String &name)
        : dodoe::Layer(name) {

    }

    void RendererPythonTestLayer::attach() {
        auto script_sys = dodoe::GetScriptSystem();

        const dodoe::FsPath script_path = dodoe::Project::ActiveProject()
            ? dodoe::Project::ProjectDirectory() / "Assets" / "Scripts" / "showcase_python_test.py"
            : dodoe::FsPath{DODOE_ROOT} / "tests/Projects/Showcase/Assets/Scripts/showcase_python_test.py";
        if (!script_sys->executePythonFile(script_path)) {
            DO_ERROR("SandboxLayer: failed to execute '{}'", script_path.string());
        }
    }

    void RendererPythonTestLayer::detach() {

    }

    void RendererPythonTestLayer::updateTick(float delta_time) {

    }

} // cutie