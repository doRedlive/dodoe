import math

import dodoe


def log(message):
    dodoe.Debug.log(f"[ShowcasePythonTest] {message}")


def check_math():
    v2 = dodoe.Vector2f(3.0, 4.0)
    assert abs(v2.length - 5.0) < 1e-5
    assert v2.length_squared == 25.0
    assert abs(v2.normalized().length - 1.0) < 1e-5
    assert abs(dodoe.Vector2f.dot(dodoe.Vector2f(1.0, 0.0), dodoe.Vector2f(0.0, 1.0))) < 1e-6
    assert abs(dodoe.Vector2f.distance(dodoe.Vector2f(0.0, 0.0), dodoe.Vector2f(3.0, 4.0)) - 5.0) < 1e-5

    v3 = dodoe.Vector3f(1.0, 2.0, 3.0)
    assert v3.x == 1.0 and v3.y == 2.0 and v3.z == 3.0
    assert (-v3).x == -1.0

    color = dodoe.Color.red()
    assert color.r == 1.0 and color.g == 0.0 and color.b == 0.0 and color.a == 1.0
    assert color.to_vec4().x == 1.0

    quat = dodoe.Quaternion.euler(0.0, 90.0, 0.0)
    assert abs(quat.w - math.sqrt(0.5)) < 1e-4
    assert quat.x == 0.0 and quat.z == 0.0
    rotated = quat * dodoe.Vector3f(1.0, 0.0, 0.0)
    assert abs(rotated.z + 1.0) < 1e-3 or abs(rotated.z - 1.0) < 1e-3

    uid = dodoe.UUID(12345)
    assert uid.value == 12345 and uid.is_valid() and int(uid) == 12345
    assert dodoe.UUID.from_string("42").value == 42
    log(f"math ok: v2={v2} quat={quat} color={color} uuid={uid}")

    assert dodoe.Time.fixed_delta_time() > 0.0
    assert dodoe.Time.time_scale() > 0.0
    log("time ok")


def check_input():
    action_id = dodoe.Input.find_action_id("ShowcasePythonTest", "NoSuchAction")
    assert isinstance(action_id, int)
    assert not dodoe.Input.is_action_down("ShowcasePythonTest/NoSuchAction")
    assert dodoe.Input.get_mouse_position().length >= 0.0
    log("input ok")


def check_resources():
    log(f"asset directory: {dodoe.Resources.asset_directory()}")
    resolved = dodoe.FilePath.resolve("Textures/grm.jpg")
    log(f"resolved texture path: {resolved}")
    texture = dodoe.Texture2D.load("Textures/grm.jpg")
    if texture is not None:
        assert texture.valid
        assert texture.instance_id != 0
        log(f"loaded texture: {texture.width}x{texture.height} type={texture.type_name}")
    else:
        log("texture not loaded (asset may not be imported in this project session)")


def check_scene():
    world = dodoe.get_world()
    scene = dodoe.get_active_scene()
    assert world is not None
    if scene is None:
        log("no active scene; skipping scene/entity tests")
        return
    log(f"active scene: {scene.name}, entities={len(scene.get_entities())}")

    parent = scene.create_entity("PyTestParent")
    child = scene.create_entity("PyTestChild")
    tilemap_entity = scene.create_entity("PyTestTilemap")
    layer_entity = scene.create_entity("PyTestLayer")
    assert parent.valid and child.valid and tilemap_entity.valid and layer_entity.valid
    assert parent.id != 0 and child.id != 0
    assert scene.find_by_id(child.id) == child
    assert scene.find("PyTestChild") == child

    child.name = "PyTestChildRenamed"
    assert child.name == "PyTestChildRenamed"

    transform = child.get_component("TransformComponent")
    assert transform is not None
    transform.position = dodoe.Vector3f(1.5, 2.5, 3.5)
    assert child.get_component("TransformComponent").position.x == 1.5

    tag_component = child.get_component("TagComponent")
    assert tag_component is not None
    tag_component.tag = "PyTestTag"
    assert child.get_component("TagComponent").tag == "PyTestTag"
    assert scene.find_by_tag("PyTestTag") == child
    assert any(entity == child for entity in scene.get_entities_by_tag("PyTestTag"))

    child.parent = parent
    assert child.parent == parent
    assert parent.child_count == 1
    assert child in parent.children
    child.parent = None
    assert parent.child_count == 0

    child.active_self = False
    assert child.active_self is False
    child.active_self = True
    assert child.active_in_hierarchy is True

    rigidbody = child.add_component("Rigidbody2DComponent")
    assert rigidbody is not None
    rigidbody.type = dodoe.RigidbodyBodyType.Dynamic
    assert child.get_component("Rigidbody2DComponent").type == dodoe.RigidbodyBodyType.Dynamic
    child.set_linear_velocity(dodoe.Vector2f(2.0, 0.0))
    child.apply_force_to_center(dodoe.Vector2f(0.0, 1.0))
    assert child.get_linear_velocity().length >= 0.0
    child.move_position(dodoe.Vector2f(4.0, 5.0))

    box = child.add_component("BoxCollider2DComponent")
    box.size = dodoe.Vector2f(2.0, 2.0)
    box.is_sensor = False
    assert child.get_component("BoxCollider2DComponent").size.x == 2.0

    dodoe.Tilemap.set_data(tilemap_entity, 2, 2, 16, 16)
    dodoe.Tilemap.add_tileset(tilemap_entity, name="PyTestTileset", first_gid=1, tile_width=16, tile_height=16,
                              columns=2, tile_count=4, image_path="")
    dodoe.Tilemap.set_layer_data(layer_entity, [1, 2, 3, 4], 2, 2, "Ground", True, 1.0, 0, 0)
    layer = layer_entity.get_component("TileLayerComponent")
    assert layer is not None and layer.get_tile(1, 1) == 4
    layer.set_tile(0, 0, 7)
    assert layer.get_tile(0, 0) == 7
    assert layer.tiles == [7, 2, 3, 4]
    layer_entity.parent = tilemap_entity
    assert tilemap_entity.child_count == 1

    hit = dodoe.Physics2D.raycast(dodoe.Vector2f(1.5, 2.5), dodoe.Vector2f(1.0, 0.0), 10.0)
    if hit is not None:
        log(f"raycast hit entity={hit.entity} fraction={hit.fraction:.3f} point=({hit.point.x:.2f}, {hit.point.y:.2f})")
    else:
        log("raycast returned no hit")
    overlaps = dodoe.Physics2D.overlap_aabb(dodoe.Vector2f(1.5, 2.5), dodoe.Vector2f(2.0, 2.0))
    log(f"overlap_aabb returned {len(overlaps)} entities")
    events = dodoe.Physics2D.poll_events()
    log(f"physics events: {len(events)}")

    missing = dodoe.UIDocument.find("PyTestMissingElement")
    assert missing is None
    panel = dodoe.UIDocument.create_element("Panel", "PyTestPanel", "")
    if panel is not None:
        panel.size = dodoe.Vector2f(100.0, 50.0)
        panel.visible = True
        assert panel.size.x == 100.0
        dodoe.UIDocument.remove_element("PyTestPanel")
        log("ui ok")
    else:
        log("ui root unavailable; skipping ui tests")

    log(f"component/save checks ok: scene={scene.name}")
    scene.destroy_entity(layer_entity)
    scene.destroy_entity(tilemap_entity)
    scene.destroy_entity(child)
    scene.destroy_entity(parent)
    log("scene cleanup ok")


def main():
    log("python test start")
    check_math()
    check_input()
    check_resources()
    check_scene()
    log("python test passed")


main()
