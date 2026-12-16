// do@Redlive

#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)

#include "runtime/core/context/system_context.h"
#include "runtime/function/input/input.h"
#include "runtime/function/input/input_manager.h"
#include "runtime/function/input/input_types.h"
#include <sol/sol.hpp>

namespace dodoe {

    static InputManager* ResolveLuaInputManager(const LuaInputManagerHandle& handle) {
        InputManager* manager = GetInputManager();
        return manager && handle.manager == manager ? manager : nullptr;
    }

    void LuaScriptBindings::clearInputSubscriptions() {
        for (UInt64 id : m_input_subscriptions) {
            Input::Unsubscribe(static_cast<InputSubscriptionId>(id));
        }
        m_input_subscriptions.clear();
    }

    void LuaScriptBindings::registerInputBindings(sol::state_view lua, sol::table dodoe_api) {
        lua.new_enum<KeyCode>("KeyCode", {
            {"Space", KeyCode::Space}, {"Apostrophe", KeyCode::Apostrophe},
            {"Comma", KeyCode::Comma}, {"Minus", KeyCode::Minus},
            {"Period", KeyCode::Period}, {"Slash", KeyCode::Slash},
            {"D0", KeyCode::D0}, {"D1", KeyCode::D1}, {"D2", KeyCode::D2},
            {"D3", KeyCode::D3}, {"D4", KeyCode::D4}, {"D5", KeyCode::D5},
            {"D6", KeyCode::D6}, {"D7", KeyCode::D7}, {"D8", KeyCode::D8},
            {"D9", KeyCode::D9}, {"Semicolon", KeyCode::Semicolon},
            {"Equal", KeyCode::Equal}, {"A", KeyCode::A}, {"B", KeyCode::B},
            {"C", KeyCode::C}, {"D", KeyCode::D}, {"E", KeyCode::E},
            {"F", KeyCode::F}, {"G", KeyCode::G}, {"H", KeyCode::H},
            {"I", KeyCode::I}, {"J", KeyCode::J}, {"K", KeyCode::K},
            {"L", KeyCode::L}, {"M", KeyCode::M}, {"N", KeyCode::N},
            {"O", KeyCode::O}, {"P", KeyCode::P}, {"Q", KeyCode::Q},
            {"R", KeyCode::R}, {"S", KeyCode::S}, {"T", KeyCode::T},
            {"U", KeyCode::U}, {"V", KeyCode::V}, {"W", KeyCode::W},
            {"X", KeyCode::X}, {"Y", KeyCode::Y}, {"Z", KeyCode::Z},
            {"LeftBracket", KeyCode::LeftBracket}, {"Backslash", KeyCode::Backslash},
            {"RightBracket", KeyCode::RightBracket}, {"GraveAccent", KeyCode::GraveAccent},
            {"World1", KeyCode::World1}, {"World2", KeyCode::World2},
            {"Escape", KeyCode::Escape}, {"Enter", KeyCode::Enter},
            {"Tab", KeyCode::Tab}, {"Backspace", KeyCode::Backspace},
            {"Insert", KeyCode::Insert}, {"Delete", KeyCode::Delete},
            {"Right", KeyCode::Right}, {"Left", KeyCode::Left},
            {"Down", KeyCode::Down}, {"Up", KeyCode::Up},
            {"PageUp", KeyCode::PageUp}, {"PageDown", KeyCode::PageDown},
            {"Home", KeyCode::Home}, {"End", KeyCode::End},
            {"CapsLock", KeyCode::CapsLock}, {"ScrollLock", KeyCode::ScrollLock},
            {"NumLock", KeyCode::NumLock}, {"PrintScreen", KeyCode::PrintScreen},
            {"Pause", KeyCode::Pause}, {"F1", KeyCode::F1}, {"F2", KeyCode::F2},
            {"F3", KeyCode::F3}, {"F4", KeyCode::F4}, {"F5", KeyCode::F5},
            {"F6", KeyCode::F6}, {"F7", KeyCode::F7}, {"F8", KeyCode::F8},
            {"F9", KeyCode::F9}, {"F10", KeyCode::F10}, {"F11", KeyCode::F11},
            {"F12", KeyCode::F12}, {"F13", KeyCode::F13}, {"F14", KeyCode::F14},
            {"F15", KeyCode::F15}, {"F16", KeyCode::F16}, {"F17", KeyCode::F17},
            {"F18", KeyCode::F18}, {"F19", KeyCode::F19}, {"F20", KeyCode::F20},
            {"F21", KeyCode::F21}, {"F22", KeyCode::F22}, {"F23", KeyCode::F23},
            {"F24", KeyCode::F24}, {"F25", KeyCode::F25},
            {"KP0", KeyCode::KP0}, {"KP1", KeyCode::KP1}, {"KP2", KeyCode::KP2},
            {"KP3", KeyCode::KP3}, {"KP4", KeyCode::KP4}, {"KP5", KeyCode::KP5},
            {"KP6", KeyCode::KP6}, {"KP7", KeyCode::KP7}, {"KP8", KeyCode::KP8},
            {"KP9", KeyCode::KP9}, {"KPDecimal", KeyCode::KPDecimal},
            {"KPDivide", KeyCode::KPDivide}, {"KPMultiply", KeyCode::KPMultiply},
            {"KPSubtract", KeyCode::KPSubtract}, {"KPAdd", KeyCode::KPAdd},
            {"KPEnter", KeyCode::KPEnter}, {"KPEqual", KeyCode::KPEqual},
            {"LeftShift", KeyCode::LeftShift}, {"LeftControl", KeyCode::LeftControl},
            {"LeftAlt", KeyCode::LeftAlt}, {"LeftSuper", KeyCode::LeftSuper},
            {"RightShift", KeyCode::RightShift}, {"RightControl", KeyCode::RightControl},
            {"RightAlt", KeyCode::RightAlt}, {"RightSuper", KeyCode::RightSuper},
            {"Menu", KeyCode::Menu}
        });
        lua.new_enum<MouseCode>("MouseCode", {
            {"None", MouseCode::None},
            {"Button0", MouseCode::Button0}, {"Button1", MouseCode::Button1},
            {"Button2", MouseCode::Button2}, {"Button3", MouseCode::Button3},
            {"Button4", MouseCode::Button4}, {"Button5", MouseCode::Button5},
            {"Button6", MouseCode::Button6}, {"Button7", MouseCode::Button7},
            {"ButtonLeft", MouseCode::ButtonLeft}, {"ButtonMiddle", MouseCode::ButtonMiddle},
            {"ButtonRight", MouseCode::ButtonRight}
        });
        lua.new_enum<InputActionValueType>("InputActionValueType", {
            {"Button", InputActionValueType::Button},
            {"Axis1D", InputActionValueType::Axis1D},
            {"Axis2D", InputActionValueType::Axis2D}
        });
        lua.new_enum<InputActionPhase>("InputActionPhase", {
            {"Waiting", InputActionPhase::Waiting},
            {"Started", InputActionPhase::Started},
            {"Performed", InputActionPhase::Performed},
            {"Canceled", InputActionPhase::Canceled}
        });
        lua.new_enum<InputInteraction>("InputInteraction", {
            {"Press", InputInteraction::Press},
            {"Hold", InputInteraction::Hold},
            {"Tap", InputInteraction::Tap},
            {"MultiTap", InputInteraction::MultiTap},
            {"Chord", InputInteraction::Chord},
            {"Toggle", InputInteraction::Toggle},
            {"Repeat", InputInteraction::Repeat}
        });
        lua.new_enum<GamepadButtonCode>("GamepadButtonCode", {
            {"A", GamepadButtonCode::A}, {"B", GamepadButtonCode::B},
            {"X", GamepadButtonCode::X}, {"Y", GamepadButtonCode::Y},
            {"LB", GamepadButtonCode::LB}, {"RB", GamepadButtonCode::RB},
            {"Back", GamepadButtonCode::Back}, {"Start", GamepadButtonCode::Start},
            {"Guide", GamepadButtonCode::Guide}, {"LeftStick", GamepadButtonCode::LeftStick},
            {"RightStick", GamepadButtonCode::RightStick},
            {"DpadUp", GamepadButtonCode::DpadUp}, {"DpadRight", GamepadButtonCode::DpadRight},
            {"DpadDown", GamepadButtonCode::DpadDown}, {"DpadLeft", GamepadButtonCode::DpadLeft}
        });
        lua.new_enum<GamepadAxisCode>("GamepadAxisCode", {
            {"LeftX", GamepadAxisCode::LeftX}, {"LeftY", GamepadAxisCode::LeftY},
            {"RightX", GamepadAxisCode::RightX}, {"RightY", GamepadAxisCode::RightY},
            {"LeftTrigger", GamepadAxisCode::LeftTrigger},
            {"RightTrigger", GamepadAxisCode::RightTrigger}
        });
        lua.new_enum<InputProcessorType>("InputProcessorType", {
            {"DeadZone", InputProcessorType::DeadZone},
            {"Normalize", InputProcessorType::Normalize},
            {"Scale", InputProcessorType::Scale},
            {"Invert", InputProcessorType::Invert},
            {"Clamp", InputProcessorType::Clamp}
        });

        dodoe_api.set("KeyCode", lua["KeyCode"]);
        dodoe_api.set("MouseCode", lua["MouseCode"]);
        dodoe_api.set("InputActionValueType", lua["InputActionValueType"]);
        dodoe_api.set("InputActionPhase", lua["InputActionPhase"]);
        dodoe_api.set("InputInteraction", lua["InputInteraction"]);
        dodoe_api.set("GamepadButtonCode", lua["GamepadButtonCode"]);
        dodoe_api.set("GamepadAxisCode", lua["GamepadAxisCode"]);
        dodoe_api.set("InputProcessorType", lua["InputProcessorType"]);

        lua.new_usertype<InputActionEvent>("InputActionEvent", sol::no_constructor,
            "action_id", sol::readonly(&InputActionEvent::action_id),
            "map_name", sol::property([](const InputActionEvent& event) {
                return std::string(event.map_name);
            }),
            "action_name", sol::property([](const InputActionEvent& event) {
                return std::string(event.action_name);
            }),
            "phase", sol::readonly(&InputActionEvent::phase),
            "readValueAsButton", [](const InputActionEvent& event) {
                if (const auto* value = std::get_if<Bool>(&event.value)) return *value;
                return false;
            },
            "readValueAsAxis", [](const InputActionEvent& event) {
                if (const auto* value = std::get_if<Float>(&event.value)) return *value;
                if (const auto* value = std::get_if<Bool>(&event.value)) return *value ? 1.0f : 0.0f;
                return 0.0f;
            },
            "readValueAsVector2", [](const InputActionEvent& event) {
                if (const auto* value = std::get_if<Vector2f>(&event.value)) return *value;
                if (const auto* value = std::get_if<Float>(&event.value)) return Vector2f(*value, 0.0f);
                if (const auto* value = std::get_if<Bool>(&event.value)) {
                    return Vector2f(*value ? 1.0f : 0.0f, 0.0f);
                }
                return Vector2f(0.0f);
            });

        lua.new_usertype<LuaInputManagerHandle>("InputManager", sol::no_constructor,
            "isValid", [](const LuaInputManagerHandle& self) {
                return ResolveLuaInputManager(self) != nullptr;
            },
            "registerActionMap", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                    sol::optional<int> priority) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->registerActionMap(String(map_name), priority.value_or(0));
            },
            "unregisterActionMap", [](const LuaInputManagerHandle& self, const std::string& map_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->unregisterActionMap(StringView(map_name));
            },
            "setActionMapEnabled", [](const LuaInputManagerHandle& self, const std::string& map_name, bool enabled) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->setActionMapEnabled(StringView(map_name), enabled);
            },
            "setActionMapConsume", [](const LuaInputManagerHandle& self, const std::string& map_name, bool consume) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->setActionMapConsume(StringView(map_name), consume);
            },
            "pushInputContext", [](const LuaInputManagerHandle& self, const std::string& map_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->pushInputContext(StringView(map_name));
            },
            "popInputContext", [](const LuaInputManagerHandle& self, const std::string& map_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->popInputContext(StringView(map_name));
            },
            "registerAction", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                 const std::string& action_name, InputActionValueType value_type) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->registerAction(StringView(map_name), String(action_name), value_type);
            },
            "bindKey", [](const LuaInputManagerHandle& self, const std::string& map_name,
                          const std::string& action_name, KeyCode key, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindKey(StringView(map_name), StringView(action_name), key,
                                                   scale.value_or(1.0f));
            },
            "bindKey2D", [](const LuaInputManagerHandle& self, const std::string& map_name,
                            const std::string& action_name, KeyCode key, const Vector2f& scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindKey2D(StringView(map_name), StringView(action_name), key, scale);
            },
            "bindMouseButton", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                  const std::string& action_name, MouseCode button, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindMouseButton(StringView(map_name), StringView(action_name), button,
                                                          scale.value_or(1.0f));
            },
            "bindMouseDelta", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                 const std::string& action_name, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindMouseDelta(StringView(map_name), StringView(action_name),
                                                          scale.value_or(1.0f));
            },
            "bindMouseWheel", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                 const std::string& action_name, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindMouseWheel(StringView(map_name), StringView(action_name),
                                                          scale.value_or(1.0f));
            },
            "bindGamepadButton", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                    const std::string& action_name, GamepadButtonCode button,
                                    sol::optional<InputDeviceId> device_id, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindGamepadButton(StringView(map_name), StringView(action_name), button,
                                                             device_id.value_or(kInvalidInputDeviceId),
                                                             scale.value_or(1.0f));
            },
            "bindGamepadAxis", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                  const std::string& action_name, GamepadAxisCode axis,
                                  sol::optional<InputDeviceId> device_id, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindGamepadAxis(StringView(map_name), StringView(action_name), axis,
                                                           device_id.value_or(kInvalidInputDeviceId),
                                                           scale.value_or(1.0f));
            },
            "bindGamepadStick", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                   const std::string& action_name, GamepadAxisCode stick_axis,
                                   sol::optional<InputDeviceId> device_id, sol::optional<float> scale) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->bindGamepadStick(StringView(map_name), StringView(action_name),
                                                            stick_axis, device_id.value_or(kInvalidInputDeviceId),
                                                            scale.value_or(1.0f));
            },
            "setBindingInteraction", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                        const std::string& action_name, InputInteraction interaction,
                                        sol::optional<float> hold_seconds) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->setBindingInteraction(StringView(map_name), StringView(action_name),
                                                                 interaction, hold_seconds.value_or(0.5f));
            },
            "setBindingTapParams", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                      const std::string& action_name, size_t binding_index, int tap_count,
                                      float tap_window_seconds) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->setBindingTapParams(StringView(map_name), StringView(action_name),
                                                               binding_index, tap_count, tap_window_seconds);
            },
            "setBindingRepeatParams", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                         const std::string& action_name, size_t binding_index, float repeat_delay,
                                         float repeat_rate) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->setBindingRepeatParams(StringView(map_name), StringView(action_name),
                                                                  binding_index, repeat_delay, repeat_rate);
            },
            "setBindingProcessor", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                      const std::string& action_name, size_t binding_index,
                                      InputProcessorType type, sol::optional<float> a, sol::optional<float> b) {
                InputManager* manager = ResolveLuaInputManager(self);
                InputProcessor processor{};
                processor.type = type;
                processor.a = a.value_or(0.0f);
                processor.b = b.value_or(1.0f);
                return manager && manager->setBindingProcessor(StringView(map_name), StringView(action_name),
                                                               binding_index, processor);
            },
            "loadActionAsset", [](const LuaInputManagerHandle& self, const std::string& absolute_path) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->loadActionAsset(String(absolute_path));
            },
            "findActionId", [](const LuaInputManagerHandle& self, const std::string& map_name,
                               const std::string& action_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->findActionId(StringView(map_name), StringView(action_name))
                               : kInvalidInputActionId;
            },
            "findActionIdQualified", [](const LuaInputManagerHandle& self, const std::string& qualified_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->findActionId(StringView(qualified_name)) : kInvalidInputActionId;
            },
            "isActionDown", [](const LuaInputManagerHandle& self, const std::string& action_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isActionDown(StringView(action_name));
            },
            "wasActionPressed", [](const LuaInputManagerHandle& self, const std::string& action_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->wasActionPressed(StringView(action_name));
            },
            "wasActionReleased", [](const LuaInputManagerHandle& self, const std::string& action_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->wasActionReleased(StringView(action_name));
            },
            "getActionAxis", [](const LuaInputManagerHandle& self, const std::string& action_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getActionAxis(StringView(action_name)) : 0.0f;
            },
            "getActionVector2", [](const LuaInputManagerHandle& self, const std::string& action_name) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getActionVector2(StringView(action_name)) : Vector2f(0.0f);
            },
            "isActionDownById", [](const LuaInputManagerHandle& self, InputActionId action_id) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isActionDown(action_id);
            },
            "wasActionPressedById", [](const LuaInputManagerHandle& self, InputActionId action_id) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->wasActionPressed(action_id);
            },
            "wasActionReleasedById", [](const LuaInputManagerHandle& self, InputActionId action_id) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->wasActionReleased(action_id);
            },
            "getActionAxisById", [](const LuaInputManagerHandle& self, InputActionId action_id) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getActionAxis(action_id) : 0.0f;
            },
            "getActionVector2ById", [](const LuaInputManagerHandle& self, InputActionId action_id) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getActionVector2(action_id) : Vector2f(0.0f);
            },
            "getMousePosition", [](const LuaInputManagerHandle& self) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getMousePosition() : Vector2f(0.0f);
            },
            "getMouseDelta", [](const LuaInputManagerHandle& self) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getMouseDelta() : Vector2f(0.0f);
            },
            "getMouseWheel", [](const LuaInputManagerHandle& self) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getMouseWheel() : Vector2f(0.0f);
            },
            "isGamepadConnected", [](const LuaInputManagerHandle& self, InputDeviceId device_id) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isGamepadConnected(device_id);
            },
            "isGamepadButtonDown", [](const LuaInputManagerHandle& self, InputDeviceId device_id,
                                      GamepadButtonCode button) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isGamepadButtonDown(device_id, button);
            },
            "isGamepadButtonPressed", [](const LuaInputManagerHandle& self, InputDeviceId device_id,
                                         GamepadButtonCode button) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isGamepadButtonPressed(device_id, button);
            },
            "isGamepadButtonReleased", [](const LuaInputManagerHandle& self, InputDeviceId device_id,
                                          GamepadButtonCode button) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isGamepadButtonReleased(device_id, button);
            },
            "getGamepadAxis", [](const LuaInputManagerHandle& self, InputDeviceId device_id, GamepadAxisCode axis) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager ? manager->getGamepadAxis(device_id, axis) : 0.0f;
            },
            "beginRebindSession", [](const LuaInputManagerHandle& self, const std::string& map_name,
                                     const std::string& action_name, size_t binding_index) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->beginRebindSession(StringView(map_name), StringView(action_name),
                                                              binding_index);
            },
            "cancelRebindSession", [](const LuaInputManagerHandle& self) {
                if (InputManager* manager = ResolveLuaInputManager(self)) manager->cancelRebindSession();
            },
            "isRebindSessionActive", [](const LuaInputManagerHandle& self) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->isRebindSessionActive();
            },
            "loadConfigOverrides", [](const LuaInputManagerHandle& self, const std::string& project_path,
                                      const std::string& user_path) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->loadConfigOverrides(FsPath(project_path), FsPath(user_path));
            },
            "saveUserConfigOverrides", [](const LuaInputManagerHandle& self, const std::string& user_path) {
                InputManager* manager = ResolveLuaInputManager(self);
                return manager && manager->saveUserConfigOverrides(FsPath(user_path));
            },
            "subscribe", [this](const LuaInputManagerHandle& self, const std::string& action_name,
                                InputActionPhase phase, sol::protected_function callback) -> UInt64 {
                if (!ResolveLuaInputManager(self)) return 0;
                auto slot = std::make_shared<sol::protected_function>(std::move(callback));
                const InputSubscriptionId id = Input::Subscribe(
                    StringView(action_name), phase,
                    [slot](const InputActionEvent& event) {
                        if (!slot || !slot->valid()) return;
                        sol::protected_function_result result = (*slot)(event);
                        if (!result.valid()) {
                            sol::error error = result;
                            DO_ERROR("Lua input subscription failed: {}", error.what());
                        }
                    });
                if (id != 0) m_input_subscriptions.insert(static_cast<UInt64>(id));
                return static_cast<UInt64>(id);
            },
            "subscribeById", [this](const LuaInputManagerHandle& self, InputActionId action_id,
                                    InputActionPhase phase, sol::protected_function callback) -> UInt64 {
                if (!ResolveLuaInputManager(self)) return 0;
                auto slot = std::make_shared<sol::protected_function>(std::move(callback));
                const InputSubscriptionId id = Input::Subscribe(
                    action_id, phase,
                    [slot](const InputActionEvent& event) {
                        if (!slot || !slot->valid()) return;
                        sol::protected_function_result result = (*slot)(event);
                        if (!result.valid()) {
                            sol::error error = result;
                            DO_ERROR("Lua input subscription failed: {}", error.what());
                        }
                    });
                if (id != 0) m_input_subscriptions.insert(static_cast<UInt64>(id));
                return static_cast<UInt64>(id);
            },
            "unsubscribe", [this](const LuaInputManagerHandle&, UInt64 subscription_id) {
                Input::Unsubscribe(static_cast<InputSubscriptionId>(subscription_id));
                m_input_subscriptions.erase(subscription_id);
            });

        dodoe_api.set_function("getInputManager", [lua]() -> sol::object {
            InputManager* manager = GetInputManager();
            if (!manager) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, LuaInputManagerHandle{manager});
        });
    }

} // namespace dodoe

#endif
