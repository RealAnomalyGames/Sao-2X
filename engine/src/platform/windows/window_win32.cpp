#include "sao/platform/windows/window_win32.hpp"
#include "sao/input/input_manager.hpp"
#include "sao/error.hpp"

#include <stdexcept>

namespace sao {

namespace {

constexpr const wchar_t* WINDOW_CLASS_NAME =
    L"Sao2XNativeWindow";

bool register_window_class(HINSTANCE instance) {
    static bool registered = false;

    if (registered) {
        return true;
    }

    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(WNDCLASSEXW);
    window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    window_class.lpfnWndProc = Win32Window::window_procedure;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(
        nullptr,
        MAKEINTRESOURCEW(32512)
    );
    window_class.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    window_class.lpszClassName = WINDOW_CLASS_NAME;

    if (!RegisterClassExW(&window_class)) {
        if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return false;
        }
    }

    registered = true;
    return true;
}

void enable_dpi_awareness() {
    // Dynamically resolve this function so the engine does not
    // require a newer Windows SDK at compile time.
    HMODULE user32 = GetModuleHandleW(L"user32.dll");

    if (!user32) {
        return;
    }

    using SetProcessDPIAwareFunction = BOOL(WINAPI*)();

    auto function = reinterpret_cast<SetProcessDPIAwareFunction>(
        GetProcAddress(user32, "SetProcessDPIAware")
    );

    if (function) {
        function();
    }
}

} // namespace

std::wstring Win32Window::to_wide(const std::string& value) {
    if (value.empty()) {
        return {};
    }

    const int required = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        value.c_str(),
        -1,
        nullptr,
        0
    );

    if (required <= 0) {
        throw EngineError(
            ErrorCode::RuntimeFailure,
            "Window title is not valid UTF-8."
        );
    }

    std::wstring result(
        static_cast<std::size_t>(required),
        L'\0'
    );

    MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        value.c_str(),
        -1,
        &result[0],
        required
    );

    result.resize(static_cast<std::size_t>(required - 1));
    return result;
}

Win32Window::Win32Window(const WindowConfig& config) {
    if (config.width <= 0 || config.height <= 0 ||
        config.minimum_width <= 0 ||
        config.minimum_height <= 0) {
        throw EngineError(
            ErrorCode::InvalidConfiguration,
            "Window dimensions must be positive."
        );
    }

    width_ = config.width;
    height_ = config.height;
    minimum_width_ = config.minimum_width;
    minimum_height_ = config.minimum_height;

    enable_dpi_awareness();

    HINSTANCE instance = GetModuleHandleW(nullptr);

    if (!register_window_class(instance)) {
        throw EngineError(
            ErrorCode::InitializationFailed,
            "Failed to register the Sao-2X window class."
        );
    }

    DWORD style = WS_OVERLAPPEDWINDOW;

    if (!config.resizable) {
        style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }

    RECT rectangle{
        0,
        0,
        config.width,
        config.height
    };

    if (!AdjustWindowRect(&rectangle, style, FALSE)) {
        throw EngineError(
            ErrorCode::InitializationFailed,
            "Failed to calculate window dimensions."
        );
    }

    const std::wstring title = to_wide(config.title);

    handle_ = CreateWindowExW(
        0,
        WINDOW_CLASS_NAME,
        title.c_str(),
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rectangle.right - rectangle.left,
        rectangle.bottom - rectangle.top,
        nullptr,
        nullptr,
        instance,
        this
    );

    if (handle_ != nullptr) {
        RegisterTouchWindow(handle_, 0);
    }

    if (!handle_) {
        throw EngineError(
            ErrorCode::InitializationFailed,
            "Failed to create the native Windows window."
        );
    }

    open_ = true;

    if (config.fullscreen) {
        set_fullscreen(true);
    }

    if (config.visible) {
        show();
    }
}

Win32Window::~Win32Window() {
    close();
}

void Win32Window::show() {
    if (!handle_) {
        return;
    }

    ShowWindow(handle_, SW_SHOW);
    UpdateWindow(handle_);
    visible_ = true;
}

void Win32Window::hide() {
    if (!handle_) {
        return;
    }

    ShowWindow(handle_, SW_HIDE);
    visible_ = false;
}

void Win32Window::close() {
    if (!handle_) {
        open_ = false;
        visible_ = false;
        fullscreen_ = false;
        return;
    }

    if (fullscreen_) {
        leave_fullscreen();
    }

    HWND window = handle_;
    handle_ = nullptr;

    UnregisterTouchWindow(handle_);

    DestroyWindow(window);

    open_ = false;
    visible_ = false;
    fullscreen_ = false;
}

void Win32Window::poll_events() {
    MSG message{};

    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            open_ = false;
            continue;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void Win32Window::set_title(const std::string& title) {
    if (!handle_) {
        return;
    }

    const std::wstring wide_title = to_wide(title);
    SetWindowTextW(handle_, wide_title.c_str());
}

void Win32Window::set_size(int width, int height) {
    if (!handle_ || width <= 0 || height <= 0 || fullscreen_) {
        return;
    }

    RECT rectangle{
        0,
        0,
        width,
        height
    };

    const DWORD style = static_cast<DWORD>(
        GetWindowLongPtrW(handle_, GWL_STYLE)
    );

    const DWORD extended_style = static_cast<DWORD>(
        GetWindowLongPtrW(handle_, GWL_EXSTYLE)
    );

    if (!AdjustWindowRectEx(
        &rectangle,
        style,
        FALSE,
        extended_style
    )) {
        return;
    }

    if (SetWindowPos(
        handle_,
        nullptr,
        0,
        0,
        rectangle.right - rectangle.left,
        rectangle.bottom - rectangle.top,
        SWP_NOMOVE | SWP_NOZORDER
    )) {
        width_ = width;
        height_ = height;
    }
}

void Win32Window::set_position(int x, int y) {
    if (!handle_ || fullscreen_) {
        return;
    }

    SetWindowPos(
        handle_,
        nullptr,
        x,
        y,
        0,
        0,
        SWP_NOSIZE | SWP_NOZORDER
    );
}

void Win32Window::set_fullscreen(bool enabled) {
    if (!handle_ || fullscreen_ == enabled) {
        return;
    }

    if (enabled) {
        enter_fullscreen();
    } else {
        leave_fullscreen();
    }
}

void Win32Window::enter_fullscreen() {
    if (!handle_ || fullscreen_) {
        return;
    }

    previous_placement_.length = sizeof(WINDOWPLACEMENT);

    if (!GetWindowPlacement(handle_, &previous_placement_)) {
        return;
    }

    previous_style_ = static_cast<DWORD>(
        GetWindowLongPtrW(handle_, GWL_STYLE)
    );

    previous_extended_style_ = static_cast<DWORD>(
        GetWindowLongPtrW(handle_, GWL_EXSTYLE)
    );

    HMONITOR monitor = MonitorFromWindow(
        handle_,
        MONITOR_DEFAULTTONEAREST
    );

    MONITORINFO monitor_info{};
    monitor_info.cbSize = sizeof(MONITORINFO);

    if (!GetMonitorInfoW(monitor, &monitor_info)) {
        return;
    }

    SetWindowLongPtrW(
        handle_,
        GWL_STYLE,
        static_cast<LONG_PTR>(WS_POPUP | WS_VISIBLE)
    );

    SetWindowLongPtrW(
        handle_,
        GWL_EXSTYLE,
        static_cast<LONG_PTR>(previous_extended_style_)
    );

    if (!SetWindowPos(
        handle_,
        HWND_TOP,
        monitor_info.rcMonitor.left,
        monitor_info.rcMonitor.top,
        monitor_info.rcMonitor.right - monitor_info.rcMonitor.left,
        monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top,
        SWP_FRAMECHANGED | SWP_NOOWNERZORDER
    )) {
        SetWindowLongPtrW(
            handle_,
            GWL_STYLE,
            static_cast<LONG_PTR>(previous_style_)
        );

        SetWindowLongPtrW(
            handle_,
            GWL_EXSTYLE,
            static_cast<LONG_PTR>(previous_extended_style_)
        );

        SetWindowPlacement(handle_, &previous_placement_);
        return;
    }

    fullscreen_ = true;
}

void Win32Window::leave_fullscreen() {
    if (!handle_ || !fullscreen_) {
        return;
    }

    SetWindowLongPtrW(
        handle_,
        GWL_STYLE,
        static_cast<LONG_PTR>(previous_style_)
    );

    SetWindowLongPtrW(
        handle_,
        GWL_EXSTYLE,
        static_cast<LONG_PTR>(previous_extended_style_)
    );

    SetWindowPlacement(handle_, &previous_placement_);

    SetWindowPos(
        handle_,
        nullptr,
        0,
        0,
        0,
        0,
        SWP_NOMOVE |
        SWP_NOSIZE |
        SWP_NOZORDER |
        SWP_NOOWNERZORDER |
        SWP_FRAMECHANGED
    );

    fullscreen_ = false;
}

bool Win32Window::is_open() const noexcept {
    return open_;
}

bool Win32Window::is_visible() const noexcept {
    return visible_;
}

bool Win32Window::is_fullscreen() const noexcept {
    return fullscreen_;
}

WindowSize Win32Window::size() const noexcept {
    return { width_, height_ };
}

WindowPosition Win32Window::position() const noexcept {
    if (!handle_) {
        return {};
    }

    RECT rectangle{};

    if (!GetWindowRect(handle_, &rectangle)) {
        return {};
    }

    return { rectangle.left, rectangle.top };
}

float Win32Window::display_scale() const noexcept {
    if (!handle_) {
        return 1.0f;
    }

    HDC device_context = GetDC(handle_);

    if (!device_context) {
        return 1.0f;
    }

    const int dpi = GetDeviceCaps(device_context, LOGPIXELSX);
    ReleaseDC(handle_, device_context);

    if (dpi <= 0) {
        return 1.0f;
    }

    return static_cast<float>(dpi) / 96.0f;
}

LRESULT CALLBACK Win32Window::window_procedure(
    HWND hwnd,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    Win32Window* window =
        reinterpret_cast<Win32Window*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA)
        );

    if (message == WM_NCCREATE) {
        const auto* create_data =
            reinterpret_cast<CREATESTRUCTW*>(lparam);

        window = static_cast<Win32Window*>(
            create_data->lpCreateParams
        );

        SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(window)
        );
    }

    if (window) {
        InputManager* input = window->input_manager_;

        switch (message) {
            case WM_SIZE:
                window->width_ = LOWORD(lparam);
                window->height_ = HIWORD(lparam);
                return 0;

            case WM_CLOSE:
                window->open_ = false;
                DestroyWindow(hwnd);
                return 0;

            case WM_DESTROY:
                window->handle_ = nullptr;
                window->open_ = false;
                window->visible_ = false;
                window->fullscreen_ = false;
                return 0;

            case WM_GETMINMAXINFO: {
                auto* limits =
                    reinterpret_cast<MINMAXINFO*>(lparam);

                limits->ptMinTrackSize.x =
                    window->minimum_width_;

                limits->ptMinTrackSize.y =
                    window->minimum_height_;

                return 0;
            }

            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
            case WM_KEYUP:
            case WM_SYSKEYUP: {
                if (!input) {
                    break;
                }

                const bool down =
                    message == WM_KEYDOWN ||
                    message == WM_SYSKEYDOWN;

                KeyCode key = KeyCode::Unknown;

                const unsigned int virtual_key =
                    static_cast<unsigned int>(wparam);

                if (virtual_key >= 'A' &&
                    virtual_key <= 'Z') {
                    key = static_cast<KeyCode>(
                        static_cast<int>(KeyCode::A) +
                        (virtual_key - 'A')
                    );
                } else if (virtual_key >= '0' &&
                           virtual_key <= '9') {
                    key = static_cast<KeyCode>(
                        static_cast<int>(KeyCode::Num0) +
                        (virtual_key - '0')
                    );
                } else if (virtual_key >= VK_F1 &&
                           virtual_key <= VK_F12) {
                    key = static_cast<KeyCode>(
                        static_cast<int>(KeyCode::F1) +
                        (virtual_key - VK_F1)
                    );
                } else {
                    switch (virtual_key) {
                        case VK_ESCAPE: key = KeyCode::Escape; break;
                        case VK_RETURN: key = KeyCode::Enter; break;
                        case VK_TAB: key = KeyCode::Tab; break;
                        case VK_SPACE: key = KeyCode::Space; break;
                        case VK_BACK: key = KeyCode::Backspace; break;
                        case VK_INSERT: key = KeyCode::Insert; break;
                        case VK_DELETE: key = KeyCode::Delete; break;
                        case VK_HOME: key = KeyCode::Home; break;
                        case VK_END: key = KeyCode::End; break;
                        case VK_PRIOR: key = KeyCode::PageUp; break;
                        case VK_NEXT: key = KeyCode::PageDown; break;
                        case VK_LEFT: key = KeyCode::Left; break;
                        case VK_RIGHT: key = KeyCode::Right; break;
                        case VK_UP: key = KeyCode::Up; break;
                        case VK_DOWN: key = KeyCode::Down; break;
                        case VK_LSHIFT: key = KeyCode::LeftShift; break;
                        case VK_RSHIFT: key = KeyCode::RightShift; break;
                        case VK_LCONTROL: key = KeyCode::LeftControl; break;
                        case VK_RCONTROL: key = KeyCode::RightControl; break;
                        case VK_LMENU: key = KeyCode::LeftAlt; break;
                        case VK_RMENU: key = KeyCode::RightAlt; break;
                        default: break;
                    }
                }

                input->set_key_state(key, down);
                return 0;
            }

            case WM_LBUTTONDOWN:
            case WM_LBUTTONUP:
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP:
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP:
            case WM_XBUTTONDOWN:
            case WM_XBUTTONUP: {
                if (!input) {
                    break;
                }

                MouseButton button = MouseButton::Left;
                bool down = false;

                switch (message) {
                    case WM_LBUTTONDOWN:
                    case WM_LBUTTONUP:
                        button = MouseButton::Left;
                        down = message == WM_LBUTTONDOWN;
                        break;

                    case WM_RBUTTONDOWN:
                    case WM_RBUTTONUP:
                        button = MouseButton::Right;
                        down = message == WM_RBUTTONDOWN;
                        break;

                    case WM_MBUTTONDOWN:
                    case WM_MBUTTONUP:
                        button = MouseButton::Middle;
                        down = message == WM_MBUTTONDOWN;
                        break;

                    case WM_XBUTTONDOWN:
                    case WM_XBUTTONUP:
                        button = HIWORD(wparam) == XBUTTON1
                            ? MouseButton::X1
                            : MouseButton::X2;

                        down = message == WM_XBUTTONDOWN;
                        break;

                    default:
                        break;
                }

                input->set_mouse_button_state(button, down);

                if (down) {
                    SetCapture(hwnd);
                } else if (message != WM_XBUTTONUP) {
                    ReleaseCapture();
                }

                return message == WM_XBUTTONDOWN ||
                       message == WM_XBUTTONUP
                    ? TRUE
                    : 0;
            }

            case WM_MOUSEMOVE:
                if (input) {
                    input->set_mouse_position(
                        static_cast<float>(
                            static_cast<short>(LOWORD(lparam))
                        ),
                        static_cast<float>(
                            static_cast<short>(HIWORD(lparam))
                        )
                    );
                }
                return 0;

            case WM_MOUSEWHEEL:
                if (input) {
                    input->add_mouse_wheel(
                        static_cast<float>(
                            GET_WHEEL_DELTA_WPARAM(wparam)
                        ) / WHEEL_DELTA
                    );
                }
                return 0;

            case WM_TOUCH: {
                if (!input) {
                    break;
                }

                const unsigned int count =
                    LOWORD(wparam);

                TOUCHINPUT touch_inputs[16]{};

                const unsigned int read_count =
                    count > 16 ? 16 : count;

                if (GetTouchInputInfo(
                    reinterpret_cast<HTOUCHINPUT>(lparam),
                    read_count,
                    touch_inputs,
                    sizeof(TOUCHINPUT)
                )) {
                    for (unsigned int i = 0;
                         i < read_count;
                         ++i) {
                        const TOUCHINPUT& touch =
                            touch_inputs[i];

                        POINT point{
                            touch.x / 100,
                            touch.y / 100
                        };

                        ScreenToClient(hwnd, &point);

                        TouchPhase phase = TouchPhase::Moved;

                        if (touch.dwFlags & TOUCHEVENTF_DOWN) {
                            phase = TouchPhase::Began;
                        } else if (touch.dwFlags & TOUCHEVENTF_UP) {
                            phase = TouchPhase::Ended;
                        }

                        input->set_touch(
                            touch.dwID,
                            static_cast<float>(point.x),
                            static_cast<float>(point.y),
                            phase
                        );

                        if (phase == TouchPhase::Ended) {
                            input->remove_touch(touch.dwID);
                        }
                    }
                }

                CloseTouchInputHandle(
                    reinterpret_cast<HTOUCHINPUT>(lparam)
                );

                return 0;
            }

            case WM_KILLFOCUS:
                if (input) {
                    for (unsigned int i = 1;
                         i < static_cast<unsigned int>(KeyCode::Count);
                         ++i) {
                        input->set_key_state(
                            static_cast<KeyCode>(i),
                            false
                        );
                    }

                    for (unsigned int i = 0;
                         i < static_cast<unsigned int>(MouseButton::Count);
                         ++i) {
                        input->set_mouse_button_state(
                            static_cast<MouseButton>(i),
                            false
                        );
                    }
                }
                return 0;

            default:
                break;
        }
    }

    return DefWindowProcW(
        hwnd,
        message,
        wparam,
        lparam
    );
}

void Win32Window::present_framebuffer(
    const std::uint32_t* pixels,
    int width,
    int height
) {
    if (!handle_ || !pixels || width <= 0 || height <= 0) {
        return;
    }

    HDC device_context = GetDC(handle_);

    if (!device_context) {
        return;
    }

    BITMAPINFO bitmap_info{};

    bitmap_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmap_info.bmiHeader.biWidth = width;
    bitmap_info.bmiHeader.biHeight = -height;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;

    RECT client_rectangle{};

    if (GetClientRect(handle_, &client_rectangle)) {
        const int client_width =
            client_rectangle.right - client_rectangle.left;

        const int client_height =
            client_rectangle.bottom - client_rectangle.top;

        if (client_width > 0 && client_height > 0) {
            StretchDIBits(
                device_context,
                0,
                0,
                client_width,
                client_height,
                0,
                0,
                width,
                height,
                pixels,
                &bitmap_info,
                DIB_RGB_COLORS,
                SRCCOPY
            );
        }
    }

    ReleaseDC(handle_, device_context);
}

void Win32Window::set_input_manager(
    InputManager* input
) noexcept {
    input_manager_ = input;
}

} // namespace sao
