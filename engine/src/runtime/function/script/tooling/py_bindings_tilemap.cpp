// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

#include "runtime/function/render/pixel2d/tileset.h"
#include "runtime/function/world/entity.h"
#include "runtime/function/world/components.h"
#include "runtime/resource/file/file_id.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/asset/asset_manager.h"

namespace dodoe::py_bindings {

    static void SetTilemapData(Entity entity, Int32 width, Int32 height, Int32 tile_width, Int32 tile_height) {
        if (!entity.valid()) return;
        if (!entity.hasComponent<TilemapComponent>()) entity.addComponent<TilemapComponent>();
        auto& map = entity.getComponent<TilemapComponent>();
        map.map_width = static_cast<UInt32>(width);
        map.map_height = static_cast<UInt32>(height);
        map.tile_width = static_cast<UInt32>(tile_width);
        map.tile_height = static_cast<UInt32>(tile_height);
        map.dirty = true;
    }

    static void AddTilesetToTilemap(Entity entity, const String& name, UInt32 first_gid,
                                    UInt32 tile_width, UInt32 tile_height, UInt32 columns,
                                    UInt32 tile_count, UInt32 margin, UInt32 spacing,
                                    const String& image_path, UInt32 texture_id, const String& source) {
        if (!entity.valid() || !entity.hasComponent<TilemapComponent>()) return;
        Tileset* tileset = nullptr;
        if (!source.empty()) {
            const String resolved = ResolveAssetPath(source);
            const ObjectID ref = ResourceManager::Self().getAssetManager()->resolvePathToRef(FileID(resolved));
            if (ref.isValid()) {
                tileset = Tileset::Create(ref);
                if (!tileset) return;
                tileset->clear();
            }
        }
        if (!tileset) tileset = Tileset::CreateTransient();
        tileset->name = name;
        tileset->first_gid = first_gid;
        tileset->tile_width = tile_width;
        tileset->tile_height = tile_height;
        tileset->columns = columns;
        tileset->tile_count = tile_count;
        tileset->margin = margin;
        tileset->spacing = spacing;
        tileset->image_path = image_path;
        tileset->texture_id = texture_id;
        auto& map = entity.getComponent<TilemapComponent>();
        map.tilesets.push_back(PPtr<Tileset>(tileset));
        map.dirty = true;
    }

    static void SetTileLayerData(Entity entity, py::iterable tiles, Int32 width, Int32 height,
                                 const String& name, Bool visible, Float opacity,
                                 Int32 offset_x, Int32 offset_y) {
        if (!entity.valid()) return;
        if (!entity.hasComponent<TileLayerComponent>()) entity.addComponent<TileLayerComponent>();
        auto& layer = entity.getComponent<TileLayerComponent>();
        layer.layer_width = static_cast<UInt32>(width);
        layer.layer_height = static_cast<UInt32>(height);
        layer.layer_name = name;
        layer.visible = visible;
        layer.opacity = opacity;
        layer.offset_x = offset_x;
        layer.offset_y = offset_y;
        layer.tiles.clear();
        for (py::handle value : tiles) {
            layer.tiles.push_back(py::cast<UInt32>(value));
        }
    }

    void RegisterTilemap(py::module_& m) {
        py::module_ tilemap = m.def_submodule("Tilemap");
        tilemap.def("set_data", &SetTilemapData,
            py::arg("entity"), py::arg("width"), py::arg("height"),
            py::arg("tile_width") = 16, py::arg("tile_height") = 16);
        tilemap.def("add_tileset", &AddTilesetToTilemap,
            py::arg("entity"), py::arg("name") = String(), py::arg("first_gid") = 1u,
            py::arg("tile_width") = 16u, py::arg("tile_height") = 16u,
            py::arg("columns") = 0u, py::arg("tile_count") = 0u,
            py::arg("margin") = 0u, py::arg("spacing") = 0u,
            py::arg("image_path") = String(), py::arg("texture_id") = 0u,
            py::arg("source") = String());
        tilemap.def("set_layer_data", &SetTileLayerData,
            py::arg("entity"), py::arg("tiles"), py::arg("width"), py::arg("height"),
            py::arg("name") = String(), py::arg("visible") = true,
            py::arg("opacity") = 1.0f, py::arg("offset_x") = 0, py::arg("offset_y") = 0);
    }

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
