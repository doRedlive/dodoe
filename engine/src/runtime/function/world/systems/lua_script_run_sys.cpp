// do@Redlive

#include "lua_script_run_sys.h"

#include "runtime/core/project/project.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/world/scene.h"
#include "runtime/function/world/world.h"
#include "runtime/function/world/components/id_component.h"
#include "runtime/function/world/components/lua_script_component.h"
#include "runtime/function/world/entity.h"

#include <algorithm>
#include <fstream>

#if defined(DODOE_LUA_ENABLED)
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <sol/sol.hpp>
#endif

namespace dodoe {

    LuaScriptRunSystem::~LuaScriptRunSystem() {
#if defined(DODOE_LUA_ENABLED)
        m_instances.clear();
        m_bindings.releaseState();
        if (m_state) {
            lua_close(m_state);
            m_state = nullptr;
        }
#endif
    }

    SystemAccess LuaScriptRunSystem::getAccess() const {
        return SystemAccessBuilder{}.hasStructuralChanges().build();
    }

    Bool LuaScriptRunSystem::initializeLua() {
#if defined(DODOE_LUA_ENABLED)
        if (m_state) return true;
        m_state = luaL_newstate();
        if (!m_state) {
            DO_ERROR("LuaScriptRunSystem: failed to create Lua state");
            return false;
        }
        sol::state_view lua(m_state);
        lua.open_libraries(sol::lib::base,
                           sol::lib::coroutine,
                           sol::lib::math,
                           sol::lib::string,
                           sol::lib::table,
                           sol::lib::utf8);
        m_bindings.registerApi(m_state);
        return true;
#else
        return false;
#endif
    }

    void LuaScriptRunSystem::start(Registry& registry) {
#if defined(DODOE_LUA_ENABLED)
        if (initializeLua()) {
            synchronizeRegistry(registry, false);
            startScripts(registry);
        }
#else
        (void)registry;
#endif
    }

    void LuaScriptRunSystem::update(Registry& registry, float dt) {
#if defined(DODOE_LUA_ENABLED)
        if (initializeLua()) {
            m_reload_poll_elapsed += std::max(0.0f, dt);
            const bool poll_file_changes = m_reload_poll_elapsed >= 0.5f;
            if (poll_file_changes) m_reload_poll_elapsed = 0.0f;
            synchronizeRegistry(registry, poll_file_changes);
            startScripts(registry);
            updateScripts(registry, dt);
        }
#else
        (void)registry;
        (void)dt;
#endif
    }

    void LuaScriptRunSystem::fixedUpdate(float fixed_dt) {
#if defined(DODOE_LUA_ENABLED)
        World* world = GetWorld();
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            if (!world || !world->containsScene(instance->entity.getScene())) {
                instance = m_instances.erase(instance);
                continue;
            }
            if (instance->loaded && instance->started) {
                invokeCallback(*instance, "onFixedUpdate", fixed_dt, true);
            }
            ++instance;
        }
#else
        (void)fixed_dt;
#endif
    }

    void LuaScriptRunSystem::finalize(Registry& registry) {
#if defined(DODOE_LUA_ENABLED)
        finalizeRegistry(registry);
#else
        (void)registry;
#endif
    }

    LuaScriptFileSignature LuaScriptRunSystem::getFileSignature(const FsPath& path) {
        LuaScriptFileSignature signature{};
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || error) return signature;
        signature.modified = std::filesystem::last_write_time(path, error);
        if (error) return {};
        signature.size = static_cast<UInt64>(std::filesystem::file_size(path, error));
        if (error) return {};

        std::ifstream source(path, std::ios::binary);
        if (!source) return {};
        UInt64 hash = 14695981039346656037ull;
        char buffer[4096];
        while (source.read(buffer, sizeof(buffer)) || source.gcount() > 0) {
            for (std::streamsize index = 0; index < source.gcount(); ++index) {
                hash = (hash ^ static_cast<unsigned char>(buffer[index])) * 1099511628211ull;
            }
        }
        if (!source.eof()) return {};
        signature.exists = true;
        signature.content_hash = hash;
        return signature;
    }

    FsPath LuaScriptRunSystem::resolveScriptPath(const String& script_path) {
        FsPath path(script_path);
        if (path.is_relative()) {
            path = Project::ActiveProject()
                ? Project::AssetDirectory() / path
                : std::filesystem::absolute(path);
        }
        return path.lexically_normal();
    }

    void LuaScriptRunSystem::synchronizeRegistry(Registry& registry, bool poll_file_changes) {
#if defined(DODOE_LUA_ENABLED)
        World* world = GetWorld();
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            if (!world || !world->containsScene(instance->entity.getScene())) {
                instance = m_instances.erase(instance);
            } else {
                ++instance;
            }
        }
        Scene* scene = registry.scene_context;
        if (!scene) return;

        DynamicArray<Entity> active_entities;
        UnorderedMap<String, LuaScriptFileSignature> signatures;
        DynamicArray<Entity> script_entities;
        for (Entity entity : registry.view<IDComponent, LuaScriptComponent>()) {
            script_entities.push_back(entity);
        }

        for (Entity entity : script_entities) {
            if (registry.valid(entity.handle())) {
                synchronizeScript(entity, poll_file_changes, signatures, active_entities);
            }
        }
        removeInactiveScripts(*scene, active_entities);
#else
        (void)registry;
        (void)poll_file_changes;
#endif
    }

    void LuaScriptRunSystem::synchronizeScript(
        Entity entity,
        bool poll_file_changes,
        UnorderedMap<String, LuaScriptFileSignature>& signatures,
        DynamicArray<Entity>& active_entities) {
#if defined(DODOE_LUA_ENABLED)
        const LuaScriptComponent component = entity.getComponent<LuaScriptComponent>();
        if (!component.enabled || component.script_path.empty()) return;

        active_entities.push_back(entity);
        const FsPath path = resolveScriptPath(component.script_path);
        auto instance = std::find_if(m_instances.begin(), m_instances.end(), [&entity](const LuaScriptInstanceState& candidate) {
            return candidate.entity == entity;
        });
        const bool path_changed = instance == m_instances.end() || instance->path != path;

        LuaScriptFileSignature signature{};
        if (path_changed || poll_file_changes) {
            const String key = path.generic_string();
            const auto cached = signatures.find(key);
            if (cached != signatures.end()) {
                signature = cached->second;
            } else {
                signature = getFileSignature(path);
                signatures.emplace(key, signature);
            }
        } else {
            signature = instance->signature;
        }

        if (!path_changed && signature == instance->signature) return;

        if (instance != m_instances.end()) {
            invokeCallback(*instance, "onFinalize");
            m_instances.erase(instance);
        }
        loadScript(entity, path, signature);
#else
        (void)entity;
        (void)poll_file_changes;
        (void)signatures;
        (void)active_entities;
#endif
    }

    void LuaScriptRunSystem::loadScript(Entity entity,
                                        const FsPath& path,
                                        const LuaScriptFileSignature& signature) {
#if defined(DODOE_LUA_ENABLED)
        LuaScriptInstanceState instance{};
        instance.entity = entity;
        instance.path = path;
        instance.signature = signature;
        if (!signature.exists) {
            DO_ERROR("Lua script '{}' is missing or unreadable", path.string());
        } else {
            sol::state_view lua(m_state);
            sol::environment environment(lua, sol::create, lua.globals());
            sol::protected_function_result result = lua.safe_script_file(
                path.string(), environment, sol::script_pass_on_error);
            if (!result.valid()) {
                sol::error error = result;
                DO_ERROR("Lua script '{}' failed to load: {}", path.string(), error.what());
            } else {
                sol::object module = result.get<sol::object>();
                if (module.get_type() != sol::type::table) {
                    DO_ERROR("Lua behaviour '{}' must return a class table derived from ScriptBehaviour", path.string());
                } else {
                    sol::table behaviour_class = module.as<sol::table>();
                    sol::table dodoe_api = lua["dodoe"];
                    sol::table script_behaviour = dodoe_api["ScriptBehaviour"];
                    sol::protected_function is_derived = script_behaviour["isDerived"];
                    sol::protected_function_result inheritance_result = is_derived(behaviour_class);
                    const bool is_behaviour = inheritance_result.valid() && inheritance_result.get<bool>();
                    sol::object constructor_object = behaviour_class["new"];
                    if (!is_behaviour || constructor_object.get_type() != sol::type::function) {
                        DO_ERROR("Lua behaviour '{}' must inherit from ScriptBehaviour", path.string());
                    } else {
                        sol::protected_function constructor = constructor_object.as<sol::protected_function>();
                        sol::protected_function_result instance_result = constructor(behaviour_class, entity);
                        if (!instance_result.valid()) {
                            sol::error error = instance_result;
                            DO_ERROR("Lua behaviour '{}' construction failed: {}", path.string(), error.what());
                        } else {
                            sol::object instance_object = instance_result.get<sol::object>();
                            if (instance_object.get_type() != sol::type::table) {
                                DO_ERROR("Lua behaviour '{}' constructor must return an instance table", path.string());
                            } else {
                                instance.script = instance_object.as<sol::table>();
                                instance.loaded = true;
                                for (const char* callback_name : {"onStart", "onUpdate", "onFixedUpdate", "onFinalize"}) {
                                    sol::object callback = instance.script[callback_name];
                                    if (callback.get_type() != sol::type::function) {
                                        DO_ERROR("Lua behaviour '{}' callback '{}' must be a function", path.string(), callback_name);
                                        instance.loaded = false;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        m_instances.push_back(std::move(instance));
#else
        (void)entity;
        (void)path;
        (void)signature;
#endif
    }

    void LuaScriptRunSystem::removeInactiveScripts(
        Scene& scene,
        const DynamicArray<Entity>& active_entities) {
#if defined(DODOE_LUA_ENABLED)
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            if (instance->entity.getScene() != &scene ||
                std::find(active_entities.begin(), active_entities.end(), instance->entity) != active_entities.end()) {
                ++instance;
                continue;
            }
            invokeCallback(*instance, "onFinalize");
            instance = m_instances.erase(instance);
        }
#else
        (void)scene;
        (void)active_entities;
#endif
    }

    void LuaScriptRunSystem::startScripts(Registry& registry) {
#if defined(DODOE_LUA_ENABLED)
        Scene* scene = registry.scene_context;
        if (!scene) return;
        for (LuaScriptInstanceState& instance : m_instances) {
            if (instance.entity.getScene() == scene && instance.loaded && !instance.started) {
                invokeCallback(instance, "onStart");
                instance.started = true;
            }
        }
#else
        (void)registry;
#endif
    }

    void LuaScriptRunSystem::updateScripts(Registry& registry, float dt) {
#if defined(DODOE_LUA_ENABLED)
        Scene* scene = registry.scene_context;
        if (!scene) return;
        for (LuaScriptInstanceState& instance : m_instances) {
            if (instance.entity.getScene() == scene && instance.loaded && instance.started) {
                invokeCallback(instance, "onUpdate", dt, true);
            }
        }
#else
        (void)registry;
        (void)dt;
#endif
    }

    void LuaScriptRunSystem::invokeCallback(LuaScriptInstanceState& instance,
                                            const char* callback_name,
                                            float dt,
                                            bool pass_dt) {
#if defined(DODOE_LUA_ENABLED)
        if (!instance.loaded || instance.failed_callbacks.find(callback_name) != instance.failed_callbacks.end()) {
            return;
        }
        const bool finalizing = String(callback_name) == "onFinalize";
        Scene* scene = instance.entity.getScene();
        World* world = GetWorld();
        if (!scene || !world || !world->containsScene(scene) ||
            (!finalizing && !scene->registry().valid(instance.entity.handle()))) return;

        sol::object callback_object = instance.script[callback_name];
        if (callback_object.get_type() != sol::type::function) return;
        sol::protected_function callback = callback_object.as<sol::protected_function>();
        sol::object game_object = instance.script["gameObject"];
        sol::table context = m_bindings.createContext(&game_object);
        sol::protected_function_result result = pass_dt
            ? callback(instance.script, context, dt)
            : callback(instance.script, context);
        if (!result.valid()) {
            sol::error error = result;
            DO_ERROR("Lua script '{}' callback '{}' failed:\n{}",
                     instance.path.string(), callback_name, error.what());
            instance.failed_callbacks.emplace(callback_name);
        }
#else
        (void)instance;
        (void)callback_name;
        (void)dt;
        (void)pass_dt;
#endif
    }

    void LuaScriptRunSystem::finalizeRegistry(Registry& registry) {
#if defined(DODOE_LUA_ENABLED)
        Scene* scene = registry.scene_context;
        if (!scene) return;
        for (auto instance = m_instances.begin(); instance != m_instances.end();) {
            if (instance->entity.getScene() != scene) {
                ++instance;
                continue;
            }
            invokeCallback(*instance, "onFinalize");
            instance = m_instances.erase(instance);
        }
#else
        (void)registry;
#endif
    }

} // namespace dodoe
