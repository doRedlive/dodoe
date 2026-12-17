// do@Redlive

#ifdef DODOE_PYTHON_ENABLED

#include "py_bindings_ui.h"

#include "runtime/core/application.h"
#include "runtime/core/context/system_context.h"
#include "runtime/function/ui/ui_manager.h"
#include "runtime/function/ui/ui_button.h"
#include "runtime/function/ui/ui_label.h"
#include "runtime/function/ui/ui_image.h"
#include "runtime/function/ui/ui_panel.h"
#include "runtime/function/ui/ui_stack_layout.h"
#include "runtime/function/ui/ui_grid_layout.h"
#include "runtime/function/ui/ui_widget.h"
#include "runtime/function/ui/ui_interactive.h"
#include "runtime/function/ui/ui_types.h"
#include "runtime/function/render/texture/texture.h"

#include <pybind11/functional.h>

namespace dodoe::py_bindings {
namespace {

    UIManager* GetUI() {
        return GetUIManager();
    }

    UIElement* FindElement(identifier id) {
        auto* ui = GetUI();
        if (!ui || !ui->getRoot()) return nullptr;

        DynamicArray<UIElement*> queue;
        queue.push_back(ui->getRoot());
        while (!queue.empty()) {
            auto* cur = queue.front();
            queue.erase(queue.begin());
            if (cur->getId() == id) return cur;
            for (const auto& child : cur->getChildren()) {
                queue.push_back(child.get());
            }
        }
        return nullptr;
    }

} // anonymous namespace

    static void ClearUICallbacks(UIElement* element) {
        if (!element) return;
        if (auto* interactive = dynamic_cast<UIInteractive*>(element)) {
            interactive->on_click = nullptr;
            interactive->on_hover_enter = nullptr;
            interactive->on_hover_leave = nullptr;
            interactive->on_press_changed = nullptr;
            interactive->on_scroll = nullptr;
        }
        for (const auto& child : element->getChildren()) {
            ClearUICallbacks(child.get());
        }
    }

    void ShutdownUI() {
        auto* ui = GetUI();
        if (ui && ui->getRoot()) {
            ClearUICallbacks(ui->getRoot());
        }
    }

void RegisterUI(py::module_& m) {
    py::class_<Rect>(m, "Rect")
        .def(py::init<>())
        .def(py::init<float, float, float, float>(), py::arg("x") = 0.0f, py::arg("y") = 0.0f, py::arg("width") = 0.0f, py::arg("height") = 0.0f)
        .def(py::init<Vector2f, Vector2f>(), py::arg("pos"), py::arg("size"))
        .def_readwrite("pos", &Rect::pos)
        .def_readwrite("size", &Rect::size);

    py::class_<NineSliceMargins>(m, "NineSliceMargins")
        .def(py::init<>())
        .def_readwrite("left", &NineSliceMargins::left)
        .def_readwrite("top", &NineSliceMargins::top)
        .def_readwrite("right", &NineSliceMargins::right)
        .def_readwrite("bottom", &NineSliceMargins::bottom);

    py::enum_<Alignment>(m, "Alignment")
        .value("Start", Alignment::Start)
        .value("Center", Alignment::Center)
        .value("End", Alignment::End)
        .value("Stretch", Alignment::Stretch)
        .export_values();

    py::class_<Thickness>(m, "Thickness")
        .def(py::init<>())
        .def(py::init<Float>())
        .def(py::init<Float, Float, Float, Float>())
        .def_readwrite("left", &Thickness::left)
        .def_readwrite("top", &Thickness::top)
        .def_readwrite("right", &Thickness::right)
        .def_readwrite("bottom", &Thickness::bottom);

    py::enum_<TextAnchor>(m, "TextAnchor")
        .value("UpperLeft", TextAnchor::UpperLeft)
        .value("UpperCenter", TextAnchor::UpperCenter)
        .value("UpperRight", TextAnchor::UpperRight)
        .value("MiddleLeft", TextAnchor::MiddleLeft)
        .value("MiddleCenter", TextAnchor::MiddleCenter)
        .value("MiddleRight", TextAnchor::MiddleRight)
        .value("LowerLeft", TextAnchor::LowerLeft)
        .value("LowerCenter", TextAnchor::LowerCenter)
        .value("LowerRight", TextAnchor::LowerRight)
        .export_values();

    py::enum_<FillMethod>(m, "FillMethod")
        .value("None", FillMethod::None)
        .value("Horizontal", FillMethod::Horizontal)
        .value("Vertical", FillMethod::Vertical)
        .value("Radial90", FillMethod::Radial90)
        .value("Radial180", FillMethod::Radial180)
        .value("Radial360", FillMethod::Radial360)
        .export_values();

    py::enum_<LayoutDirection>(m, "LayoutDirection")
        .value("Horizontal", LayoutDirection::Horizontal)
        .value("Vertical", LayoutDirection::Vertical)
        .export_values();

    py::class_<UIElement>(m, "UIElement")
        .def_property("id",
            [](UIElement& e) { return e.getId(); },
            [](UIElement& e, identifier id) { e.setId(id); })
        .def_property("visible",
            [](UIElement& e) { return e.isVisible(); },
            [](UIElement& e, Bool v) { e.setVisible(v); })
        .def_property("depth",
            [](UIElement& e) { return e.getDepth(); },
            [](UIElement& e, Float d) { e.setDepth(d); })
        .def_property("position",
            [](UIElement& e) { return e.getPosition(); },
            [](UIElement& e, const Vector2f& v) { e.setPosition(v); })
        .def_property("size",
            [](UIElement& e) { return e.getSize(); },
            [](UIElement& e, const Vector2f& v) { e.setSize(v); })
        .def_property("anchorMin",
            [](UIElement& e) { return e.getAnchorMin(); },
            [](UIElement& e, const Vector2f& v) { e.setAnchor(v, e.getAnchorMax()); })
        .def_property("anchorMax",
            [](UIElement& e) { return e.getAnchorMax(); },
            [](UIElement& e, const Vector2f& v) { e.setAnchor(e.getAnchorMin(), v); })
        .def_property("pivot",
            [](UIElement& e) { return e.getPivot(); },
            [](UIElement& e, const Vector2f& v) { e.setPivot(v); })
        .def_property("padding",
            [](UIElement& e) -> const Thickness& { return e.getPadding(); },
            [](UIElement& e, const Thickness& v) { e.setPadding(v); })
        .def_property("margin",
            [](UIElement& e) -> const Thickness& { return e.getMargin(); },
            [](UIElement& e, const Thickness& v) { e.setMargin(v); })
        .def_property_readonly("parent", [](UIElement& e) -> py::object {
            UIElement* parent = e.getParent();
            if (!parent) return py::none();
            return py::cast(parent, py::return_value_policy::reference);
        })
        .def_property_readonly("children", [](UIElement& e) {
            py::list result;
            for (const auto& child : e.getChildren()) {
                if (child) result.append(py::cast(child.get(), py::return_value_policy::reference));
            }
            return result;
        })
        .def("findChildById", &UIElement::findChildById, py::return_value_policy::reference)
        .def("getScreenPosition", &UIElement::getScreenPosition)
        .def("getLayoutSize", &UIElement::getLayoutSize)
        .def("getScreenRect", &UIElement::getScreenRect)
        .def("hitTest", &UIElement::hitTest)
        .def("invalidateLayout", &UIElement::invalidateLayout, py::arg("propagate") = true)
        .def("ensureLayout", &UIElement::ensureLayout);

    py::class_<UIInteractive, UIElement>(m, "UIInteractive")
        .def_property("interactable",
            [](UIInteractive& e) { return e.isInteractable(); },
            [](UIInteractive& e, Bool v) { e.setInteractable(v); })
        .def_property("raycastTarget",
            [](UIInteractive& e) { return e.isRaycastTarget(); },
            [](UIInteractive& e, Bool v) { e.setRaycastTarget(v); })
        .def_property_readonly("isHovered", &UIInteractive::isHovered)
        .def_property_readonly("isPressed", &UIInteractive::isPressed)
        .def("pollClicked", &UIInteractive::pollClicked)
        .def("pollEntered", &UIInteractive::pollEntered)
        .def("pollExited", &UIInteractive::pollExited)
        .def_readwrite("onClick", &UIInteractive::on_click)
        .def_readwrite("onHoverEnter", &UIInteractive::on_hover_enter)
        .def_readwrite("onHoverLeave", &UIInteractive::on_hover_leave);

    py::class_<UIWidget, UIInteractive>(m, "UIWidget")
        .def_property("color",
            [](UIWidget& e) { return e.getColor(); },
            [](UIWidget& e, const Color& v) { e.setColor(v); })
        .def_property("alpha",
            [](UIWidget& e) { return e.getAlpha(); },
            [](UIWidget& e, Float v) { e.setAlpha(v); });

    py::class_<UILabel, UIWidget>(m, "UILabel")
        .def("setText", &UILabel::setText)
        .def_property("text",
            [](UILabel& l) { return l.getText(); },
            [](UILabel& l, const String& v) { l.setText(v); })
        .def("setFontSize", &UILabel::setFontSize)
        .def_property("fontSize",
            [](UILabel& l) { return l.getFontSize(); },
            [](UILabel& l, Int v) { l.setFontSize(v); })
        .def("setTextAlignment", &UILabel::setTextAlignment)
        .def("setLineSpacing", &UILabel::setLineSpacing);

    py::class_<UIImage, UIWidget>(m, "UIImage")
        .def("setTexture", &UIImage::setTexture)
        .def("setPreserveAspect", &UIImage::setPreserveAspect)
        .def("setFlipped", &UIImage::setFlipped)
        .def_property("flipH",
            [](UIImage& i) { return i.isFlippedH(); },
            [](UIImage& i, Bool v) { i.setFlippedH(v); })
        .def_property("flipV",
            [](UIImage& i) { return i.isFlippedV(); },
            [](UIImage& i, Bool v) { i.setFlippedV(v); })
        .def_property("preserveAspect",
            [](UIImage& i) { return i.isPreserveAspect(); },
            [](UIImage& i, Bool v) { i.setPreserveAspect(v); })
        .def("setFillMethod", &UIImage::setFillMethod)
        .def("setUVRect", &UIImage::setUVRect);

    py::class_<UIButton, UIInteractive>(m, "UIButton")
        .def("setLabel", &UIButton::setLabel)
        .def_property("label",
            [](UIButton& b) { return b.getLabel(); },
            [](UIButton& b, const String& v) { b.setLabel(v); })
        .def("setPreset", &UIButton::setPreset);

    py::class_<UIPanel, UIElement>(m, "UIPanel")
        .def("setBackgroundColor", &UIPanel::setBackgroundColor)
        .def_property("backgroundColor",
            [](UIPanel& p) { return p.getBackgroundColor(); },
            [](UIPanel& p, const Color& v) { p.setBackgroundColor(v); })
        .def("setBackgroundImage", [](UIPanel& panel, py::object texture, const Rect& uv) {
            Texture2D* texture_ptr = texture.is_none() ? nullptr : texture.cast<Texture2D*>();
            panel.setBackgroundImage(texture_ptr, uv);
        }, py::arg("texture"), py::arg("uv") = Rect(0.0f, 0.0f, 1.0f, 1.0f))
        .def("setNineSlice", &UIPanel::setNineSlice)
        .def("setClipChildren", &UIPanel::setClipChildren)
        .def_property("clipChildren",
            [](UIPanel& p) { return p.isClipChildrenEnabled(); },
            [](UIPanel& p, Bool v) { p.setClipChildren(v); });

    py::class_<UIStackLayout, UIElement>(m, "UIStackLayout")
        .def_property("direction",
            &UIStackLayout::getDirection,
            [](UIStackLayout& l, LayoutDirection v) { l.setDirection(v); })
        .def("setSpacing", &UIStackLayout::setSpacing)
        .def("setChildAlignment", &UIStackLayout::setChildAlignment);

    py::class_<UIGridLayout, UIElement>(m, "UIGridLayout")
        .def("setColumns", &UIGridLayout::setColumns)
        .def("setSpacing", &UIGridLayout::setSpacing)
        .def("setCellSize", &UIGridLayout::setCellSize);

    m.def("loadUILayout", [](const String& filePath) -> Bool {
            auto* ui = GetUI();
            return ui ? ui->loadLayout(filePath) : false;
        },
        py::arg("filePath"),
        "Load a .doui layout file");

    m.def("clearUI", []() {
            auto* ui = GetUI();
            if (ui) ui->clearAll();
        },
        "Clear all UI");

    m.def("findUIButton", [](const String& id) -> UIButton* {
            auto* ui = GetUI();
            if (!ui) return nullptr;
            auto* elem = ui->findElementById(id);
            return dynamic_cast<UIButton*>(elem);
        },
        py::arg("id"),
        py::return_value_policy::reference,
        "Find a button by id");

    m.def("findUILabel", [](const String& id) -> UILabel* {
            auto* ui = GetUI();
            if (!ui) return nullptr;
            auto* elem = ui->findElementById(id);
            return dynamic_cast<UILabel*>(elem);
        },
        py::arg("id"),
        py::return_value_policy::reference,
        "Find a label by id");

    m.def("findUIImage", [](const String& id) -> UIImage* {
            auto* ui = GetUI();
            if (!ui) return nullptr;
            auto* elem = ui->findElementById(id);
            return dynamic_cast<UIImage*>(elem);
        },
        py::arg("id"),
        py::return_value_policy::reference,
        "Find an image by id");

    m.def("findUIPanel", [](const String& id) -> UIPanel* {
            auto* ui = GetUI();
            if (!ui) return nullptr;
            auto* elem = ui->findElementById(id);
            return dynamic_cast<UIPanel*>(elem);
        },
        py::arg("id"),
        py::return_value_policy::reference,
        "Find a panel by id");

    m.def("findUIElement", [](const String& id) -> UIElement* {
            auto* ui = GetUI();
            return ui ? ui->findElementById(id) : nullptr;
        },
        py::arg("id"),
        py::return_value_policy::reference,
        "Find a UI element by id");

    m.def("createUIElement", [](const String& type, const String& id, const String& parent_id) -> UIElement* {
            auto* ui = GetUI();
            return ui ? ui->createElement(type, id, parent_id) : nullptr;
        },
        py::arg("type"),
        py::arg("id"),
        py::arg("parentId") = "",
        py::return_value_policy::reference,
        "Create a UI element and add to parent");

    m.def("removeUIElement", [](const String& id) {
            auto* ui = GetUI();
            return ui ? ui->removeElement(id) : false;
        }, py::arg("id"));

    m.def("getUIRoot", []() -> UIElement* {
            auto* ui = GetUI();
            return ui ? ui->getRoot() : nullptr;
        }, py::return_value_policy::reference);

    py::module_ document = m.def_submodule("UIDocument");
    document.def("loadLayout", [](const String& file_path) {
        auto* ui = GetUI();
        return ui ? ui->loadLayout(file_path) : false;
    }, py::arg("filePath"));
    document.def("clearAll", []() {
        auto* ui = GetUI();
        if (ui) ui->clearAll();
    });
    document.def("find", [](const String& id) -> UIElement* {
        auto* ui = GetUI();
        return ui ? ui->findElementById(id) : nullptr;
    }, py::arg("id"), py::return_value_policy::reference);
    document.def("findButton", [](const String& id) -> UIButton* {
        auto* ui = GetUI();
        if (!ui) return nullptr;
        return dynamic_cast<UIButton*>(ui->findElementById(id));
    }, py::arg("id"), py::return_value_policy::reference);
    document.def("findLabel", [](const String& id) -> UILabel* {
        auto* ui = GetUI();
        if (!ui) return nullptr;
        return dynamic_cast<UILabel*>(ui->findElementById(id));
    }, py::arg("id"), py::return_value_policy::reference);
    document.def("findImage", [](const String& id) -> UIImage* {
        auto* ui = GetUI();
        if (!ui) return nullptr;
        return dynamic_cast<UIImage*>(ui->findElementById(id));
    }, py::arg("id"), py::return_value_policy::reference);
    document.def("findPanel", [](const String& id) -> UIPanel* {
        auto* ui = GetUI();
        if (!ui) return nullptr;
        return dynamic_cast<UIPanel*>(ui->findElementById(id));
    }, py::arg("id"), py::return_value_policy::reference);
    document.def("createElement", [](const String& type, const String& id, const String& parent_id) -> UIElement* {
        auto* ui = GetUI();
        return ui ? ui->createElement(type, id, parent_id) : nullptr;
    }, py::arg("type"), py::arg("id"), py::arg("parentId") = String(), py::return_value_policy::reference);
    document.def("removeElement", [](const String& id) {
        auto* ui = GetUI();
        return ui ? ui->removeElement(id) : false;
    }, py::arg("id"));
}

} // namespace dodoe::py_bindings

#endif // DODOE_PYTHON_ENABLED
