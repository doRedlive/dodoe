// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings.h"

#include "runtime/core/object/object.h"
#include "runtime/core/project/project.h"
#include "runtime/core/utils/util.h"
#include "runtime/function/animation/anim2d_clip.h"
#include "runtime/function/animation/animator_controller.h"
#include "runtime/function/audio/audio_clip.h"
#include "runtime/function/render/material/material.h"
#include "runtime/function/render/mesh_draw/mesh.h"
#include "runtime/function/render/pixel2d/sprite.h"
#include "runtime/function/render/pixel2d/tileset.h"
#include "runtime/function/render/texture/texture.h"
#include "runtime/function/world/prefab.h"
#include "runtime/resource/file/file_id.h"
#include "runtime/resource/resource_manager.h"
#include "runtime/resource/asset/asset_manager.h"
#include "runtime/resource/asset/types/texture_asset.h"

#include <filesystem>
#include <system_error>

namespace dodoe::py_bindings {

    struct PythonResourceManagerHandle {};

    struct TextureRes {
        InstanceID id{0};
        String path{};
        Float ppu{kDefaultPixelsPerUnit};

        [[nodiscard]] Bool valid() const { return id != 0; }
    };

    String ResolveAssetPath(const String& path) {
        if (path.empty()) return path;
        const FsPath p(path);
        if (p.is_absolute()) return path;
        FsPath combined;
        if (Project::ActiveProject()) {
            combined = Project::AssetDirectory() / p;
        } else {
            combined = p;
        }
        std::error_code ec;
        if (!combined.empty() && std::filesystem::exists(combined, ec)) {
            return combined.lexically_normal().string();
        }
        const FsPath absolute = std::filesystem::absolute(p, ec).lexically_normal();
        return ec ? path : String(absolute.string());
    }

    template <typename T>
    static T* LoadResourceObject(const String& path) {
        if (path.empty()) return nullptr;
        const String resolved = ResolveAssetPath(path);
        return ResourceManager::Self().loadSyncByPath<T>(FileID(resolved));
    }

    static String GetAssetDirectoryString() {
        if (!Project::ActiveProject()) return String{};
        return Project::AssetDirectory().string();
    }

    void RegisterResource(py::module_& m) {
        py::class_<Object>(m, "Object")
            .def("isValid", [](const Object& object) {
                return Object::isAlive(object.getInstanceID(), object.getGeneration());
            })
            .def("getName", &Object::getName)
            .def("getTypeName", [](const Object& object) { return String(object.getObjectTypeName()); })
            .def_property_readonly("instanceId", [](const Object& object) { return object.getInstanceID(); })
            .def_property_readonly("generation", [](const Object& object) { return object.getGeneration(); })
            .def_property_readonly("typeName", [](const Object& object) { return String(object.getObjectTypeName()); })
            .def_property_readonly("valid", [](const Object& object) {
                return Object::isAlive(object.getInstanceID(), object.getGeneration());
            })
            .def_static("findByInstanceId", [](InstanceID id) -> Object* {
                return Object::FindObjectFromInstanceID(id);
            }, py::arg("instanceId"), py::return_value_policy::reference)
            .def_static("isAlive", [](InstanceID id, UInt32 generation) {
                return Object::isAlive(id, generation);
            }, py::arg("instanceId"), py::arg("generation") = 1);

        py::class_<Texture, Object>(m, "Texture");

        py::class_<Texture2D, Texture>(m, "Texture2D")
            .def_property_readonly("width", [](const Texture2D& texture) { return texture.getWidth(); })
            .def_property_readonly("height", [](const Texture2D& texture) { return texture.getHeight(); })
            .def_static("load", [](const String& path) -> Texture2D* {
                return LoadResourceObject<Texture2D>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<TextureCubemap, Texture>(m, "TextureCubemap")
            .def_property_readonly("faceSize", [](const TextureCubemap& texture) { return texture.getFaceSize(); })
            .def_static("load", [](const String& path) -> TextureCubemap* {
                return LoadResourceObject<TextureCubemap>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<Sprite, Object>(m, "Sprite")
            .def_property_readonly("pixelsPerUnit", [](const Sprite& sprite) { return sprite.getPixelsPerUnit(); })
            .def_property_readonly("uvMinX", [](const Sprite& sprite) { return sprite.getUVMinX(); })
            .def_property_readonly("uvMinY", [](const Sprite& sprite) { return sprite.getUVMinY(); })
            .def_property_readonly("uvMaxX", [](const Sprite& sprite) { return sprite.getUVMaxX(); })
            .def_property_readonly("uvMaxY", [](const Sprite& sprite) { return sprite.getUVMaxY(); })
            .def_property_readonly("naturalSize", [](const Sprite& sprite) { return sprite.getNaturalSize(); })
            .def_property_readonly("atlasIndex", [](const Sprite& sprite) { return sprite.getAtlasIndex(); })
            .def_property("texture",
                [](const Sprite& sprite) -> py::object {
                    Texture2D* texture = sprite.getTexture().getAs<Texture2D>();
                    if (!texture) return py::none();
                    return py::cast(texture, py::return_value_policy::reference);
                },
                [](Sprite& sprite, py::object value) {
                    if (value.is_none()) {
                        sprite.setTexture(ObjectHandle{});
                        return;
                    }
                    Texture2D* texture = value.cast<Texture2D*>();
                    sprite.setTexture(texture ? texture->getHandle() : ObjectHandle{});
                })
            .def_static("load", [](const String& path) -> Sprite* {
                return LoadResourceObject<Sprite>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<Material, Object>(m, "Material")
            .def_property("color",
                [](const Material& material) { return material.getColor(); },
                [](Material& material, const Vector4f& value) { material.setColor(value); })
            .def_property("emissive",
                [](const Material& material) { return material.getEmissive(); },
                [](Material& material, const Vector3f& value) { material.setEmissive(value); })
            .def_property("metallic",
                [](const Material& material) { return material.getMetallic(); },
                [](Material& material, Float value) { material.setMetallic(value); })
            .def_property("roughness",
                [](const Material& material) { return material.getRoughness(); },
                [](Material& material, Float value) { material.setRoughness(value); })
            .def_property("baseColorTexture",
                [](const Material& material) -> py::object {
                    Texture2D* texture = material.getBaseColorTexture().getAs<Texture2D>();
                    if (!texture) return py::none();
                    return py::cast(texture, py::return_value_policy::reference);
                },
                [](Material& material, py::object value) {
                    Texture2D* texture = value.is_none() ? nullptr : value.cast<Texture2D*>();
                    material.setBaseColorTexture(texture ? PPtr<Texture2D>(texture) : PPtr<Texture2D>{});
                })
            .def_property("normalTexture",
                [](const Material& material) -> py::object {
                    Texture2D* texture = material.getNormalTexture().getAs<Texture2D>();
                    if (!texture) return py::none();
                    return py::cast(texture, py::return_value_policy::reference);
                },
                [](Material& material, py::object value) {
                    Texture2D* texture = value.is_none() ? nullptr : value.cast<Texture2D*>();
                    material.setNormalTexture(texture ? PPtr<Texture2D>(texture) : PPtr<Texture2D>{});
                })
            .def_property("metallicRoughnessTexture",
                [](const Material& material) -> py::object {
                    Texture2D* texture = material.getMetallicRoughnessTexture().getAs<Texture2D>();
                    if (!texture) return py::none();
                    return py::cast(texture, py::return_value_policy::reference);
                },
                [](Material& material, py::object value) {
                    Texture2D* texture = value.is_none() ? nullptr : value.cast<Texture2D*>();
                    material.setMetallicRoughnessTexture(texture ? PPtr<Texture2D>(texture) : PPtr<Texture2D>{});
                })
            .def_property("emissiveTexture",
                [](const Material& material) -> py::object {
                    Texture2D* texture = material.getEmissiveTexture().getAs<Texture2D>();
                    if (!texture) return py::none();
                    return py::cast(texture, py::return_value_policy::reference);
                },
                [](Material& material, py::object value) {
                    Texture2D* texture = value.is_none() ? nullptr : value.cast<Texture2D*>();
                    material.setEmissiveTexture(texture ? PPtr<Texture2D>(texture) : PPtr<Texture2D>{});
                })
            .def("loadFromJson", [](Material& material, const String& path) {
                return material.loadFromJson(ResolveAssetPath(path));
            })
            .def("saveToJson", [](const Material& material, const String& path) {
                return material.saveToJson(ResolveAssetPath(path));
            })
            .def_static("load", [](const String& path) -> Material* {
                return LoadResourceObject<Material>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<Mesh, Object>(m, "Mesh")
            .def_property("name", &Mesh::getName, &Mesh::setName)
            .def_property_readonly("boundsMin", [](const Mesh& mesh) { return mesh.getBoundsMin(); })
            .def_property_readonly("boundsMax", [](const Mesh& mesh) { return mesh.getBoundsMax(); })
            .def_property_readonly("skinned", [](const Mesh& mesh) { return mesh.isSkinned(); })
            .def_static("load", [](const String& path) -> Mesh* {
                return LoadResourceObject<Mesh>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<AudioClip, Object>(m, "AudioClip")
            .def_property_readonly("valid", [](const AudioClip& clip) { return clip.isValid(); })
            .def_property_readonly("frameCount", [](const AudioClip& clip) { return clip.getFrameCount(); })
            .def_property_readonly("sampleRate", [](const AudioClip& clip) { return clip.getSampleRate(); })
            .def_property_readonly("channelCount", [](const AudioClip& clip) { return clip.getChannelCount(); })
            .def_property_readonly("durationSeconds", [](const AudioClip& clip) { return clip.getDurationSeconds(); })
            .def_static("load", [](const String& path) -> AudioClip* {
                return LoadResourceObject<AudioClip>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<Anim2DClip, Object>(m, "Anim2DClip")
            .def_property("loop",
                [](const Anim2DClip& clip) { return clip.getLoop(); },
                [](Anim2DClip& clip, Bool value) { clip.setLoop(value); })
            .def_property("frameMs",
                [](const Anim2DClip& clip) { return clip.getFrameMs(); },
                [](Anim2DClip& clip, Float value) { clip.setFrameMs(value); })
            .def_property_readonly("totalDurationMs", [](const Anim2DClip& clip) { return clip.totalDurationMs(); })
            .def("loadFromJson", [](Anim2DClip& clip, const String& path) {
                return clip.loadFromJson(ResolveAssetPath(path));
            })
            .def("saveToJson", [](const Anim2DClip& clip, const String& path) {
                return clip.saveToJson(ResolveAssetPath(path));
            })
            .def_static("load", [](const String& path) -> Anim2DClip* {
                return LoadResourceObject<Anim2DClip>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<AnimatorController, Object>(m, "AnimatorController")
            .def_property_readonly("stateCount", [](const AnimatorController& controller) { return controller.getStateCount(); })
            .def_property_readonly("parameterCount", [](const AnimatorController& controller) { return controller.getParameterCount(); })
            .def_property_readonly("transitionCount", [](const AnimatorController& controller) { return controller.getTransitionCount(); })
            .def_property("defaultState",
                [](const AnimatorController& controller) { return controller.getDefaultState(); },
                [](AnimatorController& controller, Size_t value) { controller.setDefaultState(value); })
            .def("findState", [](const AnimatorController& controller, const String& name) {
                return controller.findState(name);
            })
            .def("loadFromJson", [](AnimatorController& controller, const String& path) {
                return controller.loadFromJson(ResolveAssetPath(path));
            })
            .def_static("load", [](const String& path) -> AnimatorController* {
                return LoadResourceObject<AnimatorController>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<Tileset, Object>(m, "Tileset")
            .def_readwrite("name", &Tileset::name)
            .def_readwrite("firstGid", &Tileset::first_gid)
            .def_readwrite("tileWidth", &Tileset::tile_width)
            .def_readwrite("tileHeight", &Tileset::tile_height)
            .def_readwrite("columns", &Tileset::columns)
            .def_readwrite("tileCount", &Tileset::tile_count)
            .def_readwrite("margin", &Tileset::margin)
            .def_readwrite("spacing", &Tileset::spacing)
            .def_readwrite("imagePath", &Tileset::image_path)
            .def_readwrite("textureId", &Tileset::texture_id)
            .def_static("load", [](const String& path) -> Tileset* {
                return LoadResourceObject<Tileset>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<Prefab, Object>(m, "Prefab")
            .def_static("load", [](const String& path) -> Prefab* {
                return LoadResourceObject<Prefab>(path);
            }, py::arg("path"), py::return_value_policy::reference);

        py::class_<TextureRes>(m, "TextureRes")
            .def(py::init<>())
            .def_readwrite("id", &TextureRes::id)
            .def_readwrite("path", &TextureRes::path)
            .def_readwrite("ppu", &TextureRes::ppu)
            .def_property_readonly("valid", &TextureRes::valid);

        py::class_<PythonResourceManagerHandle>(m, "ResourceManager")
            .def("isValid", [](const PythonResourceManagerHandle&) {
                return ResourceManager::Self().getAssetManager() != nullptr;
            })
            .def("loadTexture2D", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Texture2D>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadTextureCubemap", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<TextureCubemap>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadSprite", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Sprite>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadMaterial", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Material>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadMesh", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Mesh>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadAudioClip", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<AudioClip>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadAnim2DClip", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Anim2DClip>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadAnimatorController", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<AnimatorController>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadTileset", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Tileset>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("loadPrefab", [](const PythonResourceManagerHandle&, const String& path) {
                return LoadResourceObject<Prefab>(path);
            }, py::arg("path"), py::return_value_policy::reference)
            .def("getAssetDirectory", [](const PythonResourceManagerHandle&) {
                return GetAssetDirectoryString();
            });

        m.def("getResourceManager", []() { return PythonResourceManagerHandle{}; });

        py::module_ rm = m.def_submodule("resourceManager");
        rm.def("loadTexture", [](const String& path) -> TextureRes {
            TextureRes res;
            res.path = path;
            if (Texture2D* texture = LoadResourceObject<Texture2D>(path)) {
                res.id = texture->getInstanceID();
            }
            return res;
        });
        rm.def("getTexture", [](const String& path) -> TextureRes {
            TextureRes res;
            res.path = path;
            if (Texture2D* texture = LoadResourceObject<Texture2D>(path)) {
                res.id = texture->getInstanceID();
            }
            return res;
        });

        py::module_ resources = m.def_submodule("Resources");
        resources.def("loadTexture2D", [](const String& path) -> Texture2D* { return LoadResourceObject<Texture2D>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadCubemap", [](const String& path) -> TextureCubemap* { return LoadResourceObject<TextureCubemap>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadSprite", [](const String& path) -> Sprite* { return LoadResourceObject<Sprite>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadMaterial", [](const String& path) -> Material* { return LoadResourceObject<Material>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadMesh", [](const String& path) -> Mesh* { return LoadResourceObject<Mesh>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadAudioClip", [](const String& path) -> AudioClip* { return LoadResourceObject<AudioClip>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadAnim2DClip", [](const String& path) -> Anim2DClip* { return LoadResourceObject<Anim2DClip>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadAnimatorController", [](const String& path) -> AnimatorController* { return LoadResourceObject<AnimatorController>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadTileset", [](const String& path) -> Tileset* { return LoadResourceObject<Tileset>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("loadPrefab", [](const String& path) -> Prefab* { return LoadResourceObject<Prefab>(path); }, py::arg("path"), py::return_value_policy::reference);
        resources.def("getAssetDirectory", &GetAssetDirectoryString);
        resources.def("isValid", []() {
            return ResourceManager::Self().getAssetManager() != nullptr;
        });

        py::module_ filepath = m.def_submodule("FilePath");
        filepath.def("resolve", &ResolveAssetPath);
    }

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
