
#include "sao/input/input_manager.hpp"

#include <algorithm>
#include <cmath>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace sao {

namespace {

constexpr float ControllerDeadzone = 0.15f;
constexpr float TriggerThreshold = 0.05f;

float normalize_stick(short value, short deadzone) {
    const float magnitude = static_cast<float>(value);

    if (std::abs(magnitude) < static_cast<float>(deadzone)) {
        return 0.0f;
    }

    const float normalized = magnitude / 32767.0f;

    return std::clamp(normalized, -1.0f, 1.0f);
}

#ifdef _WIN32

struct NativeControllerGamepad {
    unsigned short buttons;
    unsigned char left_trigger;
    unsigned char right_trigger;
    short thumb_lx;
    short thumb_ly;
    short thumb_rx;
    short thumb_ry;
};

struct NativeControllerState {
    unsigned long packet_number;
    NativeControllerGamepad gamepad;
};

struct NativeControllerVibration {
    unsigned short left_motor;
    unsigned short right_motor;
};

using GetControllerStateFunction =
    unsigned long(WINAPI*)(
        unsigned long,
        NativeControllerState*
    );

using SetControllerStateFunction =
    unsigned long(WINAPI*)(
        unsigned long,
        NativeControllerVibration*
    );

struct XInputFunctions {
    HMODULE module = nullptr;
    GetControllerStateFunction get_state = nullptr;
    SetControllerStateFunction set_state = nullptr;

    XInputFunctions() {
        const wchar_t* libraries[] = {
            L"xinput1_4.dll",
            L"xinput1_3.dll",
            L"xinput9_1_0.dll"
        };

        for (const wchar_t* library : libraries) {
            module = LoadLibraryW(library);

            if (module) {
                break;
            }
        }

        if (module) {
            get_state =
                reinterpret_cast<GetControllerStateFunction>(
                    GetProcAddress(module, "XInputGetState")
                );

            set_state =
                reinterpret_cast<SetControllerStateFunction>(
                    GetProcAddress(module, "XInputSetState")
                );
        }
    }

    ~XInputFunctions() {
        if (module) {
            FreeLibrary(module);
        }
    }
};

XInputFunctions& xinput() {
    static XInputFunctions functions;
    return functions;
}

#endif

} // namespace

InputManager::InputManager() = default;

InputManager::~InputManager() = default;

void InputManager::begin_frame() {
    previous_keys_ = keys_;
    previous_mouse_buttons_ = mouse_buttons_;

    previous_mouse_position_ = mouse_position_;

    mouse_delta_ = {};
    mouse_wheel_delta_ = 0.0f;

    for (auto& touch : touches_) {
        if (touch.phase == TouchPhase::Ended ||
            touch.phase == TouchPhase::Cancelled) {
            touch = {};
        } else if (touch.active) {
            touch.phase = TouchPhase::Moved;
        }
    }

    poll_controllers();

    for (const auto& entry : bindings_) {
        previous_actions_[entry.first] =
            is_action_pressed(entry.first);
    }
}

bool InputManager::key_down(KeyCode key) const noexcept {
    const auto index = static_cast<std::size_t>(key);

    return index < keys_.size() && keys_[index];
}

bool InputManager::key_pressed(KeyCode key) const noexcept {
    const auto index = static_cast<std::size_t>(key);

    return index < keys_.size() &&
        keys_[index] && !previous_keys_[index];
}

bool InputManager::key_released(KeyCode key) const noexcept {
    const auto index = static_cast<std::size_t>(key);

    return index < keys_.size() &&
        !keys_[index] && previous_keys_[index];
}

bool InputManager::mouse_button_down(
    MouseButton button
) const noexcept {
    const auto index = static_cast<std::size_t>(button);

    return index < mouse_buttons_.size() &&
        mouse_buttons_[index];
}

bool InputManager::mouse_button_pressed(
    MouseButton button
) const noexcept {
    const auto index = static_cast<std::size_t>(button);

    return index < mouse_buttons_.size() &&
        mouse_buttons_[index] &&
        !previous_mouse_buttons_[index];
}

bool InputManager::mouse_button_released(
    MouseButton button
) const noexcept {
    const auto index = static_cast<std::size_t>(button);

    return index < mouse_buttons_.size() &&
        !mouse_buttons_[index] &&
        previous_mouse_buttons_[index];
}

InputVector2 InputManager::mouse_position() const noexcept {
    return mouse_position_;
}

InputVector2 InputManager::mouse_delta() const noexcept {
    return mouse_delta_;
}

float InputManager::mouse_wheel_delta() const noexcept {
    return mouse_wheel_delta_;
}

std::size_t InputManager::touch_count() const noexcept {
    std::size_t count = 0;

    for (const auto& touch : touches_) {
        if (touch.active) {
            ++count;
        }
    }

    return count;
}

const TouchPoint* InputManager::touches() const noexcept {
    return touches_.data();
}

bool InputManager::controller_connected(
    unsigned int index
) const noexcept {
    return index < ControllerCount &&
        controllers_[index].connected;
}

bool InputManager::controller_button_down(
    unsigned int index,
    ControllerButton button
) const noexcept {
    if (index >= ControllerCount) {
        return false;
    }

    const auto button_index =
        static_cast<std::size_t>(button);

    if (button_index >=
        static_cast<std::size_t>(ControllerButton::Count)) {
        return false;
    }

    return controllers_[index].buttons[button_index];
}

float InputManager::controller_axis(
    unsigned int index,
    ControllerAxis axis
) const noexcept {
    if (index >= ControllerCount) {
        return 0.0f;
    }

    const auto axis_index =
        static_cast<std::size_t>(axis);

    if (axis_index >=
        static_cast<std::size_t>(ControllerAxis::Count)) {
        return 0.0f;
    }

    return controllers_[index].axes[axis_index];
}

bool InputManager::vibrate(
    unsigned int index,
    float left_motor,
    float right_motor
) {
#ifdef _WIN32
    if (index >= ControllerCount ||
        !controllers_[index].connected) {
        return false;
    }

    auto& functions = xinput();

    if (!functions.set_state) {
        return false;
    }

    NativeControllerVibration vibration{};

    vibration.left_motor = static_cast<unsigned short>(
        std::clamp(left_motor, 0.0f, 1.0f) * 65535.0f
    );

    vibration.right_motor = static_cast<unsigned short>(
        std::clamp(right_motor, 0.0f, 1.0f) * 65535.0f
    );

    return functions.set_state(index, &vibration) == 0;
#else
    (void)index;
    (void)left_motor;
    (void)right_motor;
    return false;
#endif
}

void InputManager::bind_key(
    const std::string& action,
    KeyCode key
) {
    if (action.empty() || key == KeyCode::Unknown) {
        return;
    }

    bindings_[action].push_back({
        BindingType::Key,
        static_cast<int>(key),
        1.0f
    });
}

void InputManager::bind_mouse_button(
    const std::string& action,
    MouseButton button
) {
    if (action.empty()) {
        return;
    }

    bindings_[action].push_back({
        BindingType::MouseButton,
        static_cast<int>(button),
        1.0f
    });
}

void InputManager::bind_controller_button(
    const std::string& action,
    ControllerButton button
) {
    if (action.empty()) {
        return;
    }

    bindings_[action].push_back({
        BindingType::ControllerButton,
        static_cast<int>(button),
        1.0f
    });
}

void InputManager::bind_controller_axis(
    const std::string& action,
    ControllerAxis axis,
    float scale
) {
    if (action.empty()) {
        return;
    }

    bindings_[action].push_back({
        BindingType::ControllerAxis,
        static_cast<int>(axis),
        std::clamp(scale, -1.0f, 1.0f)
    });
}

void InputManager::bind_axis_keys(
    const std::string& axis,
    KeyCode negative,
    KeyCode positive
) {
    if (axis.empty()) {
        return;
    }

    axis_bindings_[axis] = {negative, positive};
}

bool InputManager::binding_down(
    const Binding& binding
) const {
    switch (binding.type) {
        case BindingType::Key:
            return key_down(
                static_cast<KeyCode>(binding.code)
            );

        case BindingType::MouseButton:
            return mouse_button_down(
                static_cast<MouseButton>(binding.code)
            );

        case BindingType::ControllerButton:
            for (unsigned int i = 0; i < ControllerCount; ++i) {
                if (controller_button_down(
                    i,
                    static_cast<ControllerButton>(binding.code)
                )) {
                    return true;
                }
            }
            return false;

        case BindingType::ControllerAxis:
            return std::abs(binding_value(binding)) > 0.5f;
    }

    return false;
}

float InputManager::binding_value(
    const Binding& binding
) const {
    switch (binding.type) {
        case BindingType::Key:
            return key_down(
                static_cast<KeyCode>(binding.code)
            ) ? binding.scale : 0.0f;

        case BindingType::MouseButton:
            return mouse_button_down(
                static_cast<MouseButton>(binding.code)
            ) ? binding.scale : 0.0f;

        case BindingType::ControllerButton:
            for (unsigned int i = 0; i < ControllerCount; ++i) {
                if (controller_button_down(
                    i,
                    static_cast<ControllerButton>(binding.code)
                )) {
                    return binding.scale;
                }
            }
            return 0.0f;

        case BindingType::ControllerAxis: {
            float result = 0.0f;

            for (unsigned int i = 0; i < ControllerCount; ++i) {
                result = std::max(
                    result,
                    std::abs(controller_axis(
                        i,
                        static_cast<ControllerAxis>(binding.code)
                    )) * std::abs(binding.scale)
                );
            }

            return result;
        }
    }

    return 0.0f;
}

bool InputManager::is_action_pressed(
    const std::string& action
) const {
    const auto found = bindings_.find(action);

    if (found == bindings_.end()) {
        return false;
    }

    for (const auto& binding : found->second) {
        if (binding_down(binding)) {
            return true;
        }
    }

    return false;
}

bool InputManager::is_action_just_pressed(
    const std::string& action
) const {
    const bool current = is_action_pressed(action);

    const auto previous = previous_actions_.find(action);

    return current &&
        (previous == previous_actions_.end() || !previous->second);
}

bool InputManager::is_action_just_released(
    const std::string& action
) const {
    const bool current = is_action_pressed(action);

    const auto previous = previous_actions_.find(action);

    return !current &&
        previous != previous_actions_.end() &&
        previous->second;
}

float InputManager::get_axis(
    const std::string& axis
) const {
    const auto found = axis_bindings_.find(axis);

    if (found == axis_bindings_.end()) {
        return 0.0f;
    }

    const auto& binding = found->second;

    const float negative =
        key_down(binding.negative) ? -1.0f : 0.0f;

    const float positive =
        key_down(binding.positive) ? 1.0f : 0.0f;

    return negative + positive;
}

void InputManager::clear_action(const std::string& action) {
    bindings_.erase(action);
    axis_bindings_.erase(action);
    previous_actions_.erase(action);
}

void InputManager::clear_mappings() {
    bindings_.clear();
    axis_bindings_.clear();
    previous_actions_.clear();
}

void InputManager::set_key_state(
    KeyCode key,
    bool down
) {
    const auto index = static_cast<std::size_t>(key);

    if (index < keys_.size()) {
        keys_[index] = down;
    }
}

void InputManager::set_mouse_button_state(
    MouseButton button,
    bool down
) {
    const auto index = static_cast<std::size_t>(button);

    if (index < mouse_buttons_.size()) {
        mouse_buttons_[index] = down;
    }
}

void InputManager::set_mouse_position(float x, float y) {
    mouse_position_ = {x, y};

    mouse_delta_.x += x - previous_mouse_position_.x;
    mouse_delta_.y += y - previous_mouse_position_.y;
}

void InputManager::add_mouse_wheel(float amount) {
    mouse_wheel_delta_ += amount;
}

void InputManager::set_touch(
    std::uint32_t id,
    float x,
    float y,
    TouchPhase phase
) {
    for (auto& touch : touches_) {
        if (touch.id == id && touch.active) {
            touch.x = x;
            touch.y = y;
            touch.phase = phase;
            return;
        }
    }

    for (auto& touch : touches_) {
        if (!touch.active) {
            touch.id = id;
            touch.x = x;
            touch.y = y;
            touch.phase = phase;
            touch.active =
                phase != TouchPhase::Ended &&
                phase != TouchPhase::Cancelled;
            return;
        }
    }
}

void InputManager::remove_touch(std::uint32_t id) {
    for (auto& touch : touches_) {
        if (touch.id == id && touch.active) {
            touch.phase = TouchPhase::Ended;
            touch.active = false;
            return;
        }
    }
}

void InputManager::poll_controllers() {
#ifdef _WIN32
    auto& functions = xinput();

    if (!functions.get_state) {
        for (auto& controller : controllers_) {
            controller = {};
        }
        return;
    }

    for (unsigned int i = 0; i < ControllerCount; ++i) {
        NativeControllerState native_state{};

        auto& controller = controllers_[i];

        if (functions.get_state(i, &native_state) != 0) {
            controller = {};
            continue;
        }

        controller.connected = true;

        const unsigned short buttons =
            native_state.gamepad.buttons;

        const auto set_button = [&](ControllerButton button,
                                    unsigned short mask) {
            controller.buttons[
                static_cast<std::size_t>(button)
            ] = (buttons & mask) != 0;
        };

        set_button(ControllerButton::DPadUp, 0x0001);
        set_button(ControllerButton::DPadDown, 0x0002);
        set_button(ControllerButton::DPadLeft, 0x0004);
        set_button(ControllerButton::DPadRight, 0x0008);
        set_button(ControllerButton::Start, 0x0010);
        set_button(ControllerButton::Back, 0x0020);
        set_button(ControllerButton::LeftStick, 0x0040);
        set_button(ControllerButton::RightStick, 0x0080);
        set_button(ControllerButton::LeftShoulder, 0x0100);
        set_button(ControllerButton::RightShoulder, 0x0200);
        set_button(ControllerButton::A, 0x1000);
        set_button(ControllerButton::B, 0x2000);
        set_button(ControllerButton::X, 0x4000);
        set_button(ControllerButton::Y, 0x8000);

        const auto& gamepad = native_state.gamepad;

        controller.axes[
            static_cast<std::size_t>(ControllerAxis::LeftX)
        ] = normalize_stick(gamepad.thumb_lx, 7849);

        controller.axes[
            static_cast<std::size_t>(ControllerAxis::LeftY)
        ] = normalize_stick(gamepad.thumb_ly, 7849);

        controller.axes[
            static_cast<std::size_t>(ControllerAxis::RightX)
        ] = normalize_stick(gamepad.thumb_rx, 8689);

        controller.axes[
            static_cast<std::size_t>(ControllerAxis::RightY)
        ] = normalize_stick(gamepad.thumb_ry, 8689);

        controller.axes[
            static_cast<std::size_t>(ControllerAxis::LeftTrigger)
        ] = gamepad.left_trigger / 255.0f;

        controller.axes[
            static_cast<std::size_t>(ControllerAxis::RightTrigger)
        ] = gamepad.right_trigger / 255.0f;
    }
#else
    // Other platform backends can populate controller state here.
#endif
}

} // namespace sao
