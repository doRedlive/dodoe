import math

import dodoe


def log(message):
    dodoe.logInfo(f"[ShowcasePythonTest] {message}")


def check_math():
    v2 = dodoe.Vector2f(3.0, 4.0)
    assert abs(v2.length - 5.0) < 1e-5
    assert v2.lengthSquared == 25.0
    assert abs(v2.getNormalized().length - 1.0) < 1e-5
    assert abs(dodoe.Vector2f.dot(dodoe.Vector2f(1.0, 0.0), dodoe.Vector2f(0.0, 1.0))) < 1e-6
    assert abs(dodoe.Vector2f.calculateDistance(dodoe.Vector2f(0.0, 0.0), dodoe.Vector2f(3.0, 4.0)) - 5.0) < 1e-5

    v3 = dodoe.Vector3f(1.0, 2.0, 3.0)
    assert v3.x == 1.0 and v3.y == 2.0 and v3.z == 3.0
    assert (-v3).x == -1.0

    color = dodoe.Color.createRed()
    assert color.r == 1.0 and color.g == 0.0 and color.b == 0.0 and color.a == 1.0
    assert color.convertToVec4().x == 1.0

    quat = dodoe.Quaternion.createFromEuler(0.0, 90.0, 0.0)
    assert abs(quat.w - math.sqrt(0.5)) < 1e-4
    assert quat.x == 0.0 and quat.z == 0.0
    rotated = quat * dodoe.Vector3f(1.0, 0.0, 0.0)
    assert abs(rotated.z + 1.0) < 1e-3 or abs(rotated.z - 1.0) < 1e-3

    uid = dodoe.UUID(12345)
    assert uid.value == 12345 and uid.isValid() and int(uid) == 12345
    assert dodoe.UUID.parseString("42").value == 42
    log(f"math ok: v2={v2} quat={quat} color={color} uuid={uid}")

    time_system = dodoe.getTimeSystem()
    assert time_system is not None and time_system.isValid()
    assert dodoe.Time.getFixedDeltaTime() > 0.0
    assert time_system.getTimeScale() > 0.0
    log("time ok")


def check_input():
    input_manager = dodoe.getInputManager()
    assert input_manager.isValid()
    action_id = input_manager.findActionId("ShowcasePythonTest", "NoSuchAction")
    assert isinstance(action_id, int)
    assert not input_manager.isActionDown("ShowcasePythonTest/NoSuchAction")
    assert input_manager.getMousePosition().length >= 0.0
    log("input ok")


def check_resources():
    resource_manager = dodoe.getResourceManager()
    assert resource_manager.isValid()
    log(f"asset directory: {resource_manager.getAssetDirectory()}")
    resolved = dodoe.FilePath.resolve("Textures/grm.jpg")
    log(f"resolved texture path: {resolved}")
    texture = resource_manager.loadTexture2D("Textures/grm.jpg")
    if texture is not None:
        assert texture.valid
        assert texture.instanceId != 0
        log(f"loaded texture: {texture.width}x{texture.height} type={texture.typeName}")
    else:
        log("texture not loaded (asset may not be imported in this project session)")


def check_scene():
    world = dodoe.getWorld()
    scene = world.getActiveScene() if world is not None else None
    assert world is not None and world.isValid()
    if scene is None or not scene.isValid():
        log("no active scene; skipping scene/entity tests")
        return
    log(f"active scene: {scene.getName()}, entities={len(scene.getEntities())}")

    parent = scene.createEntity("PyTestParent")
    child = scene.createEntity("PyTestChild")
    tilemap_entity = scene.createEntity("PyTestTilemap")
    layer_entity = scene.createEntity("PyTestLayer")
    assert parent.isValid() and child.isValid() and tilemap_entity.isValid() and layer_entity.isValid()
    assert parent.getId() != 0 and child.getId() != 0
    assert scene.findEntityByName("PyTestChild") == child

    child.name = "PyTestChildRenamed"
    assert child.name == "PyTestChildRenamed"

    transform = child.getComponent(dodoe.components.TransformComponent)
    assert transform is not None
    transform.position = dodoe.Vector3f(1.5, 2.5, 3.5)
    assert child.getComponent(dodoe.components.TransformComponent).position.x == 1.5

    tag_component = child.getComponent(dodoe.components.TagComponent)
    assert tag_component is not None
    tag_component.tag = "PyTestTag"
    assert child.getComponent(dodoe.components.TagComponent).tag == "PyTestTag"
    assert scene.findEntityByTag("PyTestTag") == child
    assert any(entity == child for entity in scene.findEntitiesByTag("PyTestTag"))

    child.parent = parent
    assert child.parent == parent
    assert parent.childCount == 1
    assert child in parent.children
    child.parent = None
    assert parent.childCount == 0

    child.activeSelf = False
    assert child.activeSelf is False
    child.activeSelf = True
    assert child.activeInHierarchy is True

    rigidbody = child.addComponent(dodoe.components.Rigidbody2DComponent)
    assert rigidbody is not None
    rigidbody.type = dodoe.RigidbodyBodyType.Dynamic
    assert child.getComponent(dodoe.components.Rigidbody2DComponent).type == dodoe.RigidbodyBodyType.Dynamic
    child.setLinearVelocity(dodoe.Vector2f(2.0, 0.0))
    child.applyForceToCenter(dodoe.Vector2f(0.0, 1.0))
    assert child.getLinearVelocity().length >= 0.0
    child.movePosition(dodoe.Vector2f(4.0, 5.0))

    box = child.addComponent(dodoe.components.BoxCollider2DComponent)
    box.size = dodoe.Vector2f(2.0, 2.0)
    box.isSensor = False
    assert child.getComponent(dodoe.components.BoxCollider2DComponent).size.x == 2.0

    dodoe.Tilemap.setData(tilemap_entity, 2, 2, 16, 16)
    dodoe.Tilemap.addTileset(tilemap_entity, name="PyTestTileset", firstGid=1, tileWidth=16, tileHeight=16,
                              columns=2, tileCount=4, imagePath="")
    dodoe.Tilemap.setLayerData(layer_entity, [1, 2, 3, 4], 2, 2, "Ground", True, 1.0, 0, 0)
    layer = layer_entity.getComponent(dodoe.components.TileLayerComponent)
    assert layer is not None and layer.getTile(1, 1) == 4
    layer.setTile(0, 0, 7)
    assert layer.getTile(0, 0) == 7
    assert layer.tiles == [7, 2, 3, 4]
    layer_entity.parent = tilemap_entity
    assert tilemap_entity.childCount == 1

    hit = dodoe.Physics2D.raycast(dodoe.Vector2f(1.5, 2.5), dodoe.Vector2f(1.0, 0.0), 10.0)
    if hit is not None:
        log(f"raycast hit entity={hit.entity} fraction={hit.fraction:.3f} point=({hit.point.x:.2f}, {hit.point.y:.2f})")
    else:
        log("raycast returned no hit")
    overlaps = dodoe.Physics2D.overlapAABB(dodoe.Vector2f(1.5, 2.5), dodoe.Vector2f(2.0, 2.0))
    log(f"overlapAABB returned {len(overlaps)} entities")
    events = dodoe.Physics2D.pollEvents()
    log(f"physics events: {len(events)}")

    missing = dodoe.UIDocument.find("PyTestMissingElement")
    assert missing is None
    panel = dodoe.UIDocument.createElement("Panel", "PyTestPanel", "")
    if panel is not None:
        panel.size = dodoe.Vector2f(100.0, 50.0)
        panel.visible = True
        assert panel.size.x == 100.0
        dodoe.UIDocument.removeElement("PyTestPanel")
        log("ui ok")
    else:
        log("ui root unavailable; skipping ui tests")

    log(f"component/save checks ok: scene={scene.getName()}")
    scene.destroyEntity(layer_entity)
    scene.destroyEntity(tilemap_entity)
    scene.destroyEntity(child)
    scene.destroyEntity(parent)
    log("scene cleanup ok")


def main():
    log("python test start")
    check_math()
    check_input()
    check_resources()
    check_scene()
    log("python test passed")


main()
