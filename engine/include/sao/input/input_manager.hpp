
#pragma once

#include "sao/input/input_types.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace sao {

class InputManager {
public:
    InputManager();
    ~InputManager();

    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;

    // Called once at the beginning of each application frame.
    void begin_frame();

    // Keyboard.
    bool key_down(KeyCode key) const noexcept;
    bool key_pressed(KeyCode key) const noexcept;
    bool key_released(KeyCode key) const noexcept;

    // Mouse.
    bool mouse_button_down(MouseButton button) const noexcept;
    bool mouse_button_pressed(MouseButton button) const noexcept;
    bool mouse_button_released(MouseButton button) const noexcept;

    InputVector2 mouse_position() const noexcept;
    InputVector2 mouse_delta() const noexcept;

    float mouse_wheel_delta() const noexcept;

    // Touch.
    std::size_t touch_count() const noexcept;
    const TouchPoint* touches() const noexcept;

    // Controllers.
    bool controller_connected(unsigned int index) const noexcept;

    bool controller_button_down(
        unsigned int index,
        ControllerButton button
    ) const noexcept;

    float controller_axis(
        unsigned int index,
        ControllerAxis axis
    ) const noexcept;

    bool vibrate(
        unsigned int index,
        float left_motor,
        float right_motor
    );

    // Input mapping.
    void bind_key(
        const std::string& action,
        KeyCode key
    );

    void bind_mouse_button(
        const std::string& action,
        MouseButton button
    );

    void bind_controller_button(
        const std::string& action,
        ControllerButton button
    );

    void bind_controller_axis(
        const std::string& action,
        ControllerAxis axis,
        float scale = 1.0f
    );

    void bind_axis_keys(
        const std::string& axis,
        KeyCode negative,
        KeyCode positive
    );

    bool is_action_pressed(const std::string& action) const;
    bool is_action_just_pressed(const std::string& action) const;
    bool is_action_just_released(const std::string& action) const;

    float get_axis(const std::string& axis) const;

    void clear_action(const std::string& action);
    void clear_mappings();

    // Native event interface.
    // Platform backends call these methods when events arrive.
    void set_key_state(KeyCode key, bool down);
    void set_mouse_button_state(MouseButton button, bool down);

    void set_mouse_position(float x, float y);
    void add_mouse_wheel(float amount);

    void set_touch(
        std::uint32_t id,
        float x,
        float y,
        TouchPhase phase
    );

    void remove_touch(std::uint32_t id);

private:
    enum class BindingType {
        Key,
        MouseButton,
        ControllerButton,
        ControllerAxis
    };

    struct Binding {
        BindingType type = BindingType::Key;
        int code = 0;
        float scale = 1.0f;
    };

    struct AxisBinding {
        KeyCode negative = KeyCode::Unknown;
        KeyCode positive = KeyCode::Unknown;
    };

    using KeyArray =
        std::array<bool, static_cast<std::size_t>(KeyCode::Count)>;

    using MouseArray =
        std::array<bool, static_cast<std::size_t>(MouseButton::Count)>;

    static constexpr std::size_t ControllerCount = 4;
    static constexpr std::size_t MaximumTouches = 16;

    bool binding_down(const Binding& binding) const;
    float binding_value(const Binding& binding) const;

    void poll_controllers();

    KeyArray keys_{};
    KeyArray previous_keys_{};

    MouseArray mouse_buttons_{};
    MouseArray previous_mouse_buttons_{};

    InputVector2 mouse_position_{};
    InputVector2 previous_mouse_position_{};
    InputVector2 mouse_delta_{};

    float mouse_wheel_delta_ = 0.0f;

    std::array<TouchPoint, MaximumTouches> touches_{};

    std::array<ControllerState, ControllerCount> controllers_{};

    std::unordered_map<std::string, std::vector<Binding>> bindings_;
    std::unordered_map<std::string, AxisBinding> axis_bindings_;

    std::unordered_map<std::string, bool> previous_actions_;
};

} // namespace sao
