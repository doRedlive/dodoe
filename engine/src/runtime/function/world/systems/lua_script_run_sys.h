// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/function/world/systems/system.h"
#include "runtime/function/script/lua/lua_script_bindings.h"

struct lua_State;

namespace dodoe {

    struct LuaScriptFileSignature {
        bool exists{false};
        UInt64 size{0};
        UInt64 content_hash{0};
        std::filesystem::file_time_type modified{};

        bool operator==(const LuaScriptFileSignature& other) const {
            return exists == other.exists && size == other.size &&
                content_hash == other.content_hash && modified == other.modified;
        }
    };

    struct LuaScriptInstanceState {
        Entity entity{};
        FsPath path{};
        LuaScriptFileSignature signature{};
        bool loaded{false};
        bool started{false};
        UnorderedSet<String> failed_callbacks{};
#if defined(DODOE_LUA_ENABLED)
        sol::table script{};
#endif
    };

    class LuaScriptRunSystem final : public System {
    public:
        ~LuaScriptRunSystem() override;

        [[nodiscard]] SystemAccess getAccess() const override;
        void start(Registry& registry) override;
        void update(Registry& registry, float dt) override;
        void finalize(Registry& registry) override;

        void fixedUpdate(float fixed_dt) override;

    private:
        Bool initializeLua();
        [[nodiscard]] static LuaScriptFileSignature getFileSignature(const FsPath& path);
        [[nodiscard]] static FsPath resolveScriptPath(const String& script_path);
        void synchronizeRegistry(Registry& registry, bool poll_file_changes);
        void synchronizeScript(Entity entity,
                              bool poll_file_changes,
                              UnorderedMap<String, LuaScriptFileSignature>& signatures,
                              DynamicArray<Entity>& active_entities);
        void loadScript(Entity entity,
                        const FsPath& path,
                        const LuaScriptFileSignature& signature);
        void removeInactiveScripts(Scene& scene, const DynamicArray<Entity>& active_entities);
        void startScripts(Registry& registry);
        void updateScripts(Registry& registry, float dt);
        void finalizeRegistry(Registry& registry);
        void invokeCallback(LuaScriptInstanceState& instance,
                           const char* callback_name,
                           float dt = 0.0f,
                           bool pass_dt = false);

        lua_State* m_state{nullptr};
        LuaScriptBindings m_bindings{};
        DynamicArray<LuaScriptInstanceState> m_instances{};
        float m_reload_poll_elapsed{0.0f};
    };

} // namespace dodoe
