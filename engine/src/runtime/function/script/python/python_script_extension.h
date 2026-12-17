// do@Redlive

#pragma once

#include "runtime/function/script/script_extension.h"

namespace dodoe {

    class PythonScriptExtension final : public ScriptExtension {
    public:
        ~PythonScriptExtension() override;

        Bool initialize() override;
        void shutdown() override;
        void onRuntimeStart() override;
        void onRuntimeUpdate(float dt) override;
        void onRuntimeFixedUpdate(float fixed_dt) override;
        void onRuntimeFinalize() override;

        Bool executeFile(const FsPath& path);

    private:
        struct PythonState;
        void loadMainScript();
        Bool invokeMainCallback(const char* callback_name, float dt = 0.0f, bool pass_dt = false);

        PythonState* m_state{nullptr};
        Bool m_main_loaded{false};
        Bool m_main_started{false};
        UnorderedSet<String> m_failed_callbacks{};
    };

} // namespace dodoe
