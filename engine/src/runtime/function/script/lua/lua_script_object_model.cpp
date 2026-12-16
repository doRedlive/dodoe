// do@Redlive

#include "lua_script_object_model.h"

#if defined(DODOE_LUA_ENABLED)
#include <sol/sol.hpp>

namespace dodoe {

    void RegisterLuaScriptObjectModel(sol::state_view lua) {
        const sol::protected_function_result result = lua.safe_script(R"(
            local entityStore = setmetatable({}, { __mode = "k" })

            GameObject = {}
            GameObject.__index = GameObject

            function GameObject.new(entity)
                if not entity or not entity:isValid() then
                    return nil
                end
                local gameObject = setmetatable({}, GameObject)
                entityStore[gameObject] = entity
                return gameObject
            end

            function GameObject:isValid()
                local entity = entityStore[self]
                return entity ~= nil and entity:isValid()
            end

            function GameObject:getName()
                local entity = entityStore[self]
                return entity and entity:getName() or ""
            end

            function GameObject:getComponent(componentType)
                local entity = entityStore[self]
                return entity and entity:getComponent(componentType) or nil
            end

            function GameObject:getTransform()
                return self:getComponent(dodoe.components.TransformComponent)
            end

            function GameObject:destroy()
                local entity = entityStore[self]
                if not entity then
                    return false
                end
                entityStore[self] = nil
                return entity:destroy()
            end

            dodoe.GameObject = GameObject

            local nativeFindEntityByName = dodoe.scene.findEntityByName
            local nativeFindEntityByTag = dodoe.scene.findEntityByTag
            local nativeCreateEntity = dodoe.scene.createEntity

            function dodoe.scene.findEntityByName(name)
                return GameObject.new(nativeFindEntityByName(name))
            end

            function dodoe.scene.findEntityByTag(tag)
                return GameObject.new(nativeFindEntityByTag(tag))
            end

            function dodoe.scene.createEntity(name)
                return GameObject.new(nativeCreateEntity(name))
            end

            ScriptBehaviour = {}
            ScriptBehaviour.__index = ScriptBehaviour

            function ScriptBehaviour:extend()
                local class = {}
                class.__index = class
                setmetatable(class, { __index = self })
                return class
            end

            function ScriptBehaviour.isDerived(class)
                if type(class) ~= "table" then
                    return false
                end
                local metatable = getmetatable(class)
                while type(metatable) == "table" do
                    local parent = rawget(metatable, "__index")
                    if parent == ScriptBehaviour then
                        return true
                    end
                    if type(parent) ~= "table" then
                        return false
                    end
                    metatable = getmetatable(parent)
                end
                return false
            end

            function ScriptBehaviour:new(entity)
                local instance = setmetatable({}, self)
                instance.gameObject = GameObject.new(entity)
                return instance
            end

            function ScriptBehaviour:onStart(_) end
            function ScriptBehaviour:onUpdate(_, _) end
            function ScriptBehaviour:onFixedUpdate(_, _) end
            function ScriptBehaviour:onFinalize(_) end

            dodoe.ScriptBehaviour = ScriptBehaviour
        )", sol::script_pass_on_error);
        if (!result.valid()) {
            sol::error error = result;
            DO_ERROR("Lua script object model registration failed: {}", error.what());
        }
    }

} // namespace dodoe

#endif
