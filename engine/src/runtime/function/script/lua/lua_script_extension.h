// do@Redlive

#pragma once

#include "runtime/function/script/script_extension.h"
#include "runtime/function/script/lua/lua_script_bindings.h"

struct lua_State;

namespace dodoe {

    class LuaScriptExtension final : public ScriptExtension {
    public:
        ~LuaScriptExtension() override;

        Bool initialize() override;
        void shutdown() override;
        void onRuntimeStart() override;
        void onRuntimeUpdate(float dt) override;
        void onRuntimeFixedUpdate(float fixed_dt) override;
        void onRuntimeFinalize() override;

        Bool executeFile(const FsPath& path);

    private:
        void loadMainScript();
        Bool invokeMainCallback(const char* callback_name, float dt = 0.0f, bool pass_dt = false);

        lua_State* m_state{nullptr};
        LuaScriptBindings m_bindings{};
#if defined(DODOE_LUA_ENABLED)
        sol::table m_main_script{};
#endif
        Bool m_main_loaded{false};
        Bool m_main_started{false};
        UnorderedSet<String> m_failed_callbacks{};
    };

} // namespace dodoe
