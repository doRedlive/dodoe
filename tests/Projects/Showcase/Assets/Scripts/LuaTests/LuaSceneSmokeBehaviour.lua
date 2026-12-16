local LuaSceneSmokeBehaviour = dodoe.ScriptBehaviour:extend()

function LuaSceneSmokeBehaviour:onStart()
    local world = dodoe.getWorld()
    assert(world ~= nil and world:isValid(), "getWorld should return the active world")
    local scene = world:getActiveScene()
    assert(scene ~= nil and scene:isValid(), "world should provide the active scene")

    local duck = scene:findEntityByName("Duck")
    if duck then
        assert(duck:isValid(), "findEntityByName should return a valid GameObject")
        assert(duck:getName() == "Duck", "found GameObject name should match")
    else
        dodoe.logWarn("[LuaSceneSmokeBehaviour] Duck not present in this scene")
    end

    local taggedDuck = scene:findEntityByTag("Duck")
    if taggedDuck then
        assert(taggedDuck:isValid(), "findEntityByTag should return a valid GameObject")
        dodoe.logInfo("[LuaSceneSmokeBehaviour] findEntityByTag passed")
    else
        dodoe.logWarn("[LuaSceneSmokeBehaviour] no entity with tag Duck")
    end

    assert(scene:findEntityByName("LuaTestEntityMissing") == nil,
        "missing entity should return nil")

    self.created = scene:createEntity("LuaSceneSmokeTemporary")
    assert(self.created and self.created:isValid(), "createEntity should return a valid GameObject")

    local transform = self.created:getComponent(dodoe.components.TransformComponent)
    assert(transform ~= nil, "new scene entity should have TransformComponent")
    transform.position = Vector3(2, 3, 4)
    local position = transform.position
    assert(position.x == 2 and position.y == 3 and position.z == 4,
        "TransformComponent read/write round-trip failed")

    dodoe.logInfo("[LuaSceneSmokeBehaviour] lookup, creation, and component access passed")
end

function LuaSceneSmokeBehaviour:onFinalize()
    if self.created and self.created:isValid() then
        self.created:destroy()
    end
    dodoe.logInfo("[LuaSceneSmokeBehaviour] onFinalize")
end

return LuaSceneSmokeBehaviour
