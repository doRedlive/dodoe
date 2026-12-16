local state = {
    updated = false,
    fixed_updated = false,
    temporary = nil,
}

dodoe.logInfo("[LuaMainSmoke] main.lua loaded")

return {
    doStart = function(ctx)
        assert(ctx.apiVersion == 1, "unexpected Lua API version")
        assert(ctx.scene ~= nil, "main context should expose the active scene")
        assert(ctx.dodoe == dodoe, "main context should expose dodoe")

        dodoe.logInfo("[LuaMainSmoke] doStart scene=" .. ctx.scene:getName())

        local duck = ctx.scene:findEntityByName("Duck")
        if duck then
            assert(duck:isValid(), "found entity should be valid")
            assert(duck:getComponent(dodoe.components.TransformComponent) ~= nil,
                "Duck should have a TransformComponent")
            dodoe.logInfo("[LuaMainSmoke] scene entity lookup passed")
        else
            dodoe.logWarn("[LuaMainSmoke] Duck not present in the active scene")
        end

        state.temporary = ctx.scene:createEntity("LuaMainSmokeTemporary")
        assert(state.temporary and state.temporary:isValid(), "createEntity should return a valid GameObject")
        state.started = true

        local texture = dodoe.resources.loadTexture2D("Textures/grm.jpg")
        if texture then
            assert(texture:isValid(), "loaded texture handle should be valid")
            assert(texture.width > 0 and texture.height > 0, "loaded texture should expose dimensions")
            dodoe.logInfo("[LuaMainSmoke] Texture2D loaded " .. texture.width .. "x" .. texture.height)
        else
            dodoe.logWarn("[LuaMainSmoke] Texture2D asset was not available")
        end
    end,

    doUpdate = function(ctx, dt)
        assert(state.started, "doUpdate ran before doStart")
        assert(type(dt) == "number", "doUpdate should receive dt")
        if not state.updated then
            dodoe.logInfo("[LuaMainSmoke] doUpdate passed")
            state.updated = true
        end
    end,

    doFixedUpdate = function(ctx, fixedDt)
        assert(type(fixedDt) == "number", "doFixedUpdate should receive fixedDt")
        if not state.fixed_updated then
            dodoe.logInfo("[LuaMainSmoke] doFixedUpdate passed")
            state.fixed_updated = true
        end
    end,

    doFinalize = function(ctx)
        dodoe.logInfo("[LuaMainSmoke] doFinalize entered")
        if state.temporary and state.temporary:isValid() then
            state.temporary:destroy()
        end
        dodoe.logInfo("[LuaMainSmoke] doFinalize")
    end,
}
