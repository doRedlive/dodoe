// do@Redlive

#pragma once

#include "dopch.h"

#ifdef DODOE_PYTHON_ENABLED

#include "pybind11/pybind11.h"

namespace py = pybind11;

namespace pybind11::detail {

    template <>
    struct type_caster<dodoe::String> : string_caster<dodoe::String> {};

}

#include "runtime/function/world/entity.h"
#include "runtime/function/world/scene.h"

namespace dodoe::py_bindings {

    struct ComponentType {
        String name;
    };

    struct ComponentRegistry {
        std::function<py::object(Entity&)> add_func;
        std::function<py::object(Entity&)> get_func;
        std::function<bool(Entity&)> has_func;
        std::function<void(Entity&)> remove_func;
    };

    const ComponentRegistry* FindComponentRegistry(const String& type_name);
    void RegisterComponentRegistry(const String& type_name, ComponentRegistry registry);

    template <typename T>
    void RegisterComponentType(const String& type_name) {
        ComponentRegistry registry{};
        registry.add_func = [](Entity& self) -> py::object {
            if (!self.valid()) return py::none();
            if (self.hasComponent<T>()) {
                return py::cast(self.getComponent<T>(), py::return_value_policy::reference);
            }
            return py::cast(self.addComponent<T>(), py::return_value_policy::reference);
        };
        registry.get_func = [](Entity& self) -> py::object {
            if (!self.valid() || !self.hasComponent<T>()) { return py::none(); }
            return py::cast(self.getComponent<T>(), py::return_value_policy::reference);
        };
        registry.has_func = [](Entity& self) -> bool { return self.valid() && self.hasComponent<T>(); };
        registry.remove_func = [](Entity& self) { if (self.hasComponent<T>()) { self.removeComponent<T>(); } };
        RegisterComponentRegistry(type_name, std::move(registry));
        py::module_::import("dodoe").attr("components").attr(type_name.c_str()) =
            py::cast(ComponentType{type_name});
    }

    String ResolveAssetPath(const String& path);
    void Shutdown();
    void ShutdownUI();

    void RegisterAll(py::module_& dodoe_module);

    void RegisterCore(py::module_& dodoe_module);
    void RegisterUI(py::module_& dodoe_module);
    void RegisterResource(py::module_& dodoe_module);
    void RegisterEntity(py::module_& dodoe_module);
    void RegisterWorld(py::module_& dodoe_module);
    void RegisterGeneratedComponents(py::module_& m);
    void RegisterPhysics(py::module_& m);
    void RegisterTilemap(py::module_& m);

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
