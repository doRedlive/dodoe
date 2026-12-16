local LuaApiSmokeBehaviour = dodoe.ScriptBehaviour:extend()

function LuaApiSmokeBehaviour:onStart(ctx)
    assert(self.gameObject and self.gameObject:isValid(), "ScriptBehaviour should provide gameObject")
    assert(ctx.gameObject and ctx.gameObject:isValid(), "callback context should provide gameObject")

    self.transform = self.gameObject:getComponent(dodoe.components.TransformComponent)
    assert(self.transform ~= nil, "typed getComponent should return TransformComponent")

    dodoe.logInfo("[LuaApiSmokeBehaviour] onStart: " .. self.gameObject:getName())
end

function LuaApiSmokeBehaviour:onUpdate(ctx, dt)
    assert(type(dt) == "number", "onUpdate should receive dt")
    if not self.updated then
        local position = self.transform.position
        self.transform.position = Vector3(position.x, position.y + 0.01, position.z)
        self.updated = true
        dodoe.logInfo("[LuaApiSmokeBehaviour] onUpdate and Transform write passed")
    end
end

function LuaApiSmokeBehaviour:onFixedUpdate(ctx, fixedDt)
    assert(type(fixedDt) == "number", "onFixedUpdate should receive fixedDt")
    if not self.fixedUpdated then
        self.fixedUpdated = true
        dodoe.logInfo("[LuaApiSmokeBehaviour] onFixedUpdate passed")
    end
end

function LuaApiSmokeBehaviour:onFinalize(ctx)
    dodoe.logInfo("[LuaApiSmokeBehaviour] onFinalize")
end

return LuaApiSmokeBehaviour
