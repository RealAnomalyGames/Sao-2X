
#pragma once

#include <cstdint>

namespace sao {

enum class KeyCode : std::uint16_t {
    Unknown = 0,

    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

    Num0, Num1, Num2, Num3, Num4,
    Num5, Num6, Num7, Num8, Num9,

    Escape,
    Enter,
    Tab,
    Space,
    Backspace,

    Insert,
    Delete,
    Home,
    End,
    PageUp,
    PageDown,

    Left,
    Right,
    Up,
    Down,

    LeftShift,
    RightShift,
    LeftControl,
    RightControl,
    LeftAlt,
    RightAlt,

    F1, F2, F3, F4, F5, F6,
    F7, F8, F9, F10, F11, F12,

    Count
};

enum class MouseButton : std::uint8_t {
    Left,
    Right,
    Middle,
    X1,
    X2,
    Count
};

enum class ControllerButton : std::uint8_t {
    A,
    B,
    X,
    Y,
    LeftShoulder,
    RightShoulder,
    Back,
    Start,
    LeftStick,
    RightStick,
    DPadUp,
    DPadDown,
    DPadLeft,
    DPadRight,
    Count
};

enum class ControllerAxis : std::uint8_t {
    LeftX,
    LeftY,
    RightX,
    RightY,
    LeftTrigger,
    RightTrigger,
    Count
};

enum class TouchPhase : std::uint8_t {
    Began,
    Moved,
    Ended,
    Cancelled
};

struct TouchPoint {
    std::uint32_t id = 0;
    float x = 0.0f;
    float y = 0.0f;
    TouchPhase phase = TouchPhase::Began;
    bool active = false;
};

struct InputVector2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct ControllerState {
    bool connected = false;
    bool buttons[static_cast<unsigned int>(
        ControllerButton::Count
    )]{};

    float axes[static_cast<unsigned int>(
        ControllerAxis::Count
    )]{};
};

} // namespace sao
