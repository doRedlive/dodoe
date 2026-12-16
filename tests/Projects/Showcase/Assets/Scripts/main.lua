local state = {
    updated = false,
    fixed_updated = false,
    temporary = nil,
}

dodoe.logInfo("[LuaMainSmoke] main.lua loaded")

return {
    doStart = function()
        local world = dodoe.getWorld()
        assert(world ~= nil and world:isValid(), "getWorld should return the active world")
        local scene = world:getActiveScene()
        assert(scene ~= nil and scene:isValid(), "world should provide the active scene")
        assert(world:getScene(scene:getName()) ~= nil, "world should resolve scenes by name")

        dodoe.logInfo("[LuaMainSmoke] doStart scene=" .. scene:getName())

        local duck = scene:findEntityByName("Duck")
        if duck then
            assert(duck:isValid(), "found entity should be valid")
            assert(duck:getComponent(dodoe.components.TransformComponent) ~= nil,
                "Duck should have a TransformComponent")
            dodoe.logInfo("[LuaMainSmoke] scene entity lookup passed")
        else
            dodoe.logWarn("[LuaMainSmoke] Duck not present in the active scene")
        end

        state.temporary = scene:createEntity("LuaMainSmokeTemporary")
        assert(state.temporary and state.temporary:isValid(), "createEntity should return a valid GameObject")
        state.started = true

        local resource_manager = dodoe.getResourceManager()
        assert(resource_manager ~= nil and resource_manager:isValid(), "getResourceManager should return the manager")
        local texture = resource_manager:loadTexture2D("Textures/grm.jpg")
        if texture then
            assert(texture:isValid(), "loaded texture handle should be valid")
            assert(texture.width > 0 and texture.height > 0, "loaded texture should expose dimensions")
            dodoe.logInfo("[LuaMainSmoke] Texture2D loaded " .. texture.width .. "x" .. texture.height)
        else
            dodoe.logWarn("[LuaMainSmoke] Texture2D asset was not available")
        end
    end,

    doUpdate = function(dt)
        assert(state.started, "doUpdate ran before doStart")
        assert(type(dt) == "number", "doUpdate should receive dt")
        if not state.updated then
            dodoe.logInfo("[LuaMainSmoke] doUpdate passed")
            state.updated = true
        end
    end,

    doFixedUpdate = function(fixedDt)
        assert(type(fixedDt) == "number", "doFixedUpdate should receive fixedDt")
        if not state.fixed_updated then
            dodoe.logInfo("[LuaMainSmoke] doFixedUpdate passed")
            state.fixed_updated = true
        end
    end,

    doFinalize = function()
        dodoe.logInfo("[LuaMainSmoke] doFinalize entered")
        if state.temporary and state.temporary:isValid() then
            state.temporary:destroy()
        end
        dodoe.logInfo("[LuaMainSmoke] doFinalize")
    end,
}
