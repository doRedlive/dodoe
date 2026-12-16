local LuaResourceSmokeBehaviour = dodoe.ScriptBehaviour:extend()

local function report(label, resource)
    if not resource then
        dodoe.logWarn("[LuaResourceSmokeBehaviour] resource unavailable: " .. label)
        return nil
    end

    assert(resource:isValid(), label .. " handle should be valid")
    dodoe.logInfo("[LuaResourceSmokeBehaviour] loaded " .. label .. " type=" .. resource:getTypeName())
    return resource
end

function LuaResourceSmokeBehaviour:onStart()
    local resource_manager = dodoe.getResourceManager()
    assert(resource_manager ~= nil and resource_manager:isValid(), "getResourceManager should return the manager")
    local texture = report("Texture2D", resource_manager:loadTexture2D("Textures/grm.jpg"))
    if texture then
        assert(texture.width > 0 and texture.height > 0, "Texture2D dimensions should be positive")
    end

    local cubemap = report(
        "TextureCubemap",
        resource_manager:loadTextureCubemap("Textures/Skybox/skybox_specular.docubemap"))
    if cubemap then
        assert(cubemap.faceSize > 0, "cubemap face size should be positive")
    end

    local material = report(
        "Material",
        resource_manager:loadMaterial("materials/DamagedHelmet_0.domat"))
    if material then
        assert(type(material.roughness) == "number", "Material roughness should be readable")
    end

    local mesh = report("Mesh", resource_manager:loadMesh("Models/Duck/Duck.gltf"))
    if mesh then
        assert(type(mesh.isSkinned) == "boolean", "Mesh skin flag should be readable")
        assert(type(mesh.meshName) == "string", "Mesh name should be a Lua string")
    end

    assert(resource_manager:loadTexture2D("Textures/LuaTestMissing.png") == nil,
        "missing resource should return nil")
    dodoe.logInfo("[LuaResourceSmokeBehaviour] resource loaders and invalid-path handling passed")
end

return LuaResourceSmokeBehaviour

