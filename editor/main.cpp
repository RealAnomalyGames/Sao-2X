
#include "sao/engine.hpp"
#include "sao/config.hpp"
#include "sao/scene/scene.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/assets/asset_pipeline.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr wchar_t WINDOW_CLASS[] = L"Sao2XEditorWindow";
constexpr wchar_t VIEWPORT_CLASS[] = L"Sao2XEditorViewport";

enum ControlId {
    ID_SCENE_LIST = 1001,
    ID_ASSET_LIST,
    ID_OBJECT_NAME,
    ID_POS_X,
    ID_POS_Y,
    ID_POS_Z,
    ID_ROT_X,
    ID_ROT_Y,
    ID_ROT_Z,
    ID_SCALE_X,
    ID_SCALE_Y,
    ID_SCALE_Z,
    ID_ADD_OBJECT,
    ID_NEW_SCENE,
    ID_APPLY,
    ID_REFRESH_ASSETS,
    ID_FILE_NEW_SCENE,
    ID_FILE_EXIT,
    ID_HELP_ABOUT
};

struct EditorState {
    sao::Engine engine;
    std::unique_ptr<sao::AssetPipeline> assets;

    HWND window = nullptr;
    HWND hierarchy = nullptr;
    HWND asset_list = nullptr;
    HWND viewport = nullptr;
    HWND inspector_name = nullptr;
    HWND fields[9]{};

    HWND add_object_button = nullptr;
    HWND new_scene_button = nullptr;
    HWND apply_button = nullptr;
    HWND refresh_button = nullptr;

    sao::GameObject* selected_object = nullptr;
    std::uint64_t selected_id = 0;
    std::size_t visible_object_count = 0;
    std::wstring status = L"Ready";

    bool initialized = false;
};

EditorState g;

std::wstring widen(const std::string& value) {
    if (value.empty()) return {};

    const int size = MultiByteToWideChar(
        CP_UTF8, 0, value.c_str(), -1, nullptr, 0
    );

    if (size <= 0) {
        return std::wstring(value.begin(), value.end());
    }

    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, value.c_str(), -1, result.data(), size
    );

    if (!result.empty() && result.back() == L'\0') {
        result.pop_back();
    }

    return result;
}

std::string narrow(const std::wstring& value) {
    if (value.empty()) return {};

    const int size = WideCharToMultiByte(
        CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr
    );

    if (size <= 0) {
        return std::string(value.begin(), value.end());
    }

    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, value.c_str(), -1,
        result.data(), size, nullptr, nullptr
    );

    if (!result.empty() && result.back() == '\0') {
        result.pop_back();
    }

    return result;
}

void set_text(HWND control, const std::wstring& value) {
    if (control) SetWindowTextW(control, value.c_str());
}

std::wstring get_text(HWND control) {
    if (!control) return {};

    const int length = GetWindowTextLengthW(control);
    std::wstring value(static_cast<std::size_t>(length) + 1, L'\0');

    GetWindowTextW(control, value.data(), length + 1);
    value.resize(static_cast<std::size_t>(length));

    return value;
}

HWND make_control(
    const wchar_t* type,
    const wchar_t* text,
    DWORD style,
    int id,
    HWND parent
) {
    return CreateWindowExW(
        0,
        type,
        text,
        WS_CHILD | WS_VISIBLE | style,
        0, 0, 100, 24,
        parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr),
        nullptr
    );
}

void set_status(const std::wstring& message) {
    g.status = message;

    if (g.window) {
        SetWindowTextW(g.window, (L"Sao-2X Editor - " + message).c_str());
    }

    if (g.viewport) {
        InvalidateRect(g.viewport, nullptr, TRUE);
    }
}

void add_label(HWND parent, const wchar_t* text, int x, int y, int width) {
    HWND label = make_control(
        L"STATIC", text, SS_LEFT, 0, parent
    );

    SetWindowPos(
        label, nullptr, x, y, width, 20,
        SWP_NOZORDER | SWP_NOACTIVATE
    );
}

void add_scene_to_hierarchy(sao::GameObject& object) {
    const std::wstring label =
        widen(object.name()) + L"  [" +
        std::to_wstring(object.id()) + L"]";

    const LRESULT index = SendMessageW(
        g.hierarchy, LB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(label.c_str())
    );

    if (index != LB_ERR && index != LB_ERRSPACE) {
        SendMessageW(
            g.hierarchy,
            LB_SETITEMDATA,
            static_cast<WPARAM>(index),
            static_cast<LPARAM>(object.id())
        );
    }

    ++g.visible_object_count;
}

void refresh_hierarchy() {
    if (!g.hierarchy) return;

    SendMessageW(g.hierarchy, LB_RESETCONTENT, 0, 0);
    g.visible_object_count = 0;
    g.selected_object = nullptr;
    g.selected_id = 0;

    sao::Scene* scene = g.engine.scenes().active_scene();

    if (scene) {
        scene->visit_objects([](sao::GameObject& object) {
            add_scene_to_hierarchy(object);
        });
    }

    if (g.viewport) {
        InvalidateRect(g.viewport, nullptr, TRUE);
    }
}

void refresh_assets() {
    if (!g.asset_list || !g.assets) return;

    SendMessageW(g.asset_list, LB_RESETCONTENT, 0, 0);

    std::error_code error;
    const auto asset_directory =
        std::filesystem::current_path(error) / "assets";

    if (error || !std::filesystem::exists(asset_directory, error)) {
        set_status(L"No assets directory found");
        return;
    }

    g.assets->scan(asset_directory.string(), true);

    for (const auto& asset : g.assets->assets()) {
        const std::wstring entry =
            widen(asset.name) + L"  (" +
            widen(asset.extension) + L")";

        SendMessageW(
            g.asset_list,
            LB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(entry.c_str())
        );
    }

    set_status(
        L"Assets refreshed: " +
        std::to_wstring(g.assets->assets().size())
    );
}

void select_object(std::uint64_t id) {
    sao::Scene* scene = g.engine.scenes().active_scene();

    g.selected_object = scene ? scene->find_object(id) : nullptr;
    g.selected_id = g.selected_object ? id : 0;

    if (!g.selected_object) {
        set_text(g.inspector_name, L"");
        for (HWND field : g.fields) set_text(field, L"");
        return;
    }

    const auto& object = *g.selected_object;
    const auto& transform = object.transform();

    set_text(g.inspector_name, widen(object.name()));

    const float values[9] = {
        transform.position.x,
        transform.position.y,
        transform.position.z,
        transform.rotation.x,
        transform.rotation.y,
        transform.rotation.z,
        transform.scale.x,
        transform.scale.y,
        transform.scale.z
    };

    for (int i = 0; i < 9; ++i) {
        wchar_t buffer[64]{};
        swprintf(buffer, 64, L"%.3f", values[i]);
        set_text(g.fields[i], buffer);
    }

    if (g.viewport) InvalidateRect(g.viewport, nullptr, TRUE);
}

void create_scene() {
    const std::string name =
        "Scene " + std::to_string(g.engine.scenes().scene_count() + 1);

    sao::Scene& scene = g.engine.scenes().create_scene(name);
    g.engine.scenes().set_active_scene(scene.name());

    refresh_hierarchy();
    set_status(L"Created " + widen(name));
}

void create_object() {
    sao::Scene* scene = g.engine.scenes().active_scene();

    if (!scene) {
        create_scene();
        scene = g.engine.scenes().active_scene();
    }

    if (!scene) {
        set_status(L"Could not create an object: no active scene");
        return;
    }

    sao::GameObject& object = scene->create_object("GameObject");
    const std::uint64_t id = object.id();

    refresh_hierarchy();
    select_object(id);

    const int count = static_cast<int>(
        SendMessageW(g.hierarchy, LB_GETCOUNT, 0, 0)
    );

    if (count > 0) {
        SendMessageW(g.hierarchy, LB_SETCURSEL, count - 1, 0);
    }

    set_status(L"Created GameObject");
}

bool read_float(HWND control, float& output) {
    const std::wstring value = get_text(control);

    if (value.empty()) return false;

    wchar_t* end = nullptr;
    const float parsed = std::wcstof(value.c_str(), &end);

    if (end == value.c_str() || *end != L'\0') {
        return false;
    }

    output = parsed;
    return true;
}

void apply_inspector() {
    if (!g.selected_object) {
        set_status(L"Select an object first");
        return;
    }

    const std::wstring name = get_text(g.inspector_name);

    if (!name.empty()) {
        g.selected_object->set_name(narrow(name));
    }

    float values[9]{};

    for (int i = 0; i < 9; ++i) {
        if (!read_float(g.fields[i], values[i])) {
            set_status(L"Invalid transform value");
            return;
        }
    }

    auto& transform = g.selected_object->transform();

    transform.position = {
        values[0], values[1], values[2]
    };

    transform.rotation = {
        values[3], values[4], values[5]
    };

    transform.scale = {
        values[6], values[7], values[8]
    };

    const std::uint64_t id = g.selected_id;
    refresh_hierarchy();
    select_object(id);

    set_status(L"Object changes applied");
}

void layout_controls(HWND window, int width, int height) {
    constexpr int margin = 8;
    constexpr int left_width = 230;
    constexpr int right_width = 270;
    constexpr int bottom_height = 170;
    constexpr int button_height = 26;

    const int usable_height = std::max(100, height - bottom_height - margin * 3);
    const int center_x = margin + left_width + margin;
    const int center_width = std::max(
        120, width - left_width - right_width - margin * 4
    );

    const int right_x = center_x + center_width + margin;
    const int right_inner_width = std::max(180, right_width - margin);

    SetWindowPos(
        g.hierarchy, nullptr,
        margin, 30, left_width, usable_height - 68,
        SWP_NOZORDER
    );

    SetWindowPos(
        g.add_object_button, nullptr,
        margin, usable_height - 30, 108, button_height,
        SWP_NOZORDER
    );

    SetWindowPos(
        g.new_scene_button, nullptr,
        margin + 114, usable_height - 30, 108, button_height,
        SWP_NOZORDER
    );

    SetWindowPos(
        g.viewport, nullptr,
        center_x, 30, center_width, usable_height,
        SWP_NOZORDER
    );

    SetWindowPos(
        g.inspector_name, nullptr,
        right_x, 50, right_inner_width, 24,
        SWP_NOZORDER
    );

    const wchar_t* labels[9] = {
        L"Position X", L"Position Y", L"Position Z",
        L"Rotation X", L"Rotation Y", L"Rotation Z",
        L"Scale X", L"Scale Y", L"Scale Z"
    };

    for (int i = 0; i < 9; ++i) {
        const int y = 100 + i * 44;

        HWND label = GetDlgItem(window, 2000 + i);

        if (label) {
            SetWindowPos(
                label, nullptr, right_x, y,
                92, 22, SWP_NOZORDER
            );
        }

        SetWindowPos(
            g.fields[i], nullptr,
            right_x + 96, y - 2,
            right_inner_width - 96, 24,
            SWP_NOZORDER
        );
    }

    SetWindowPos(
        g.apply_button, nullptr,
        right_x, 510, right_inner_width, button_height,
        SWP_NOZORDER
    );

    const int bottom_y = height - bottom_height + margin;

    SetWindowPos(
        g.asset_list, nullptr,
        margin, bottom_y + 24,
        width - margin * 2, bottom_height - 60,
        SWP_NOZORDER
    );

    SetWindowPos(
        g.refresh_button, nullptr,
        margin, height - 32, 130, button_height,
        SWP_NOZORDER
    );
}

void create_menu(HWND window) {
    HMENU menu = CreateMenu();
    HMENU file = CreatePopupMenu();
    HMENU help = CreatePopupMenu();

    AppendMenuW(file, MF_STRING, ID_FILE_NEW_SCENE, L"New Scene");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, ID_FILE_EXIT, L"Exit");

    AppendMenuW(help, MF_STRING, ID_HELP_ABOUT, L"About Sao-2X Editor");

    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"File");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Help");

    SetMenu(window, menu);
}

void create_editor_controls(HWND window) {
    add_label(window, L"SCENE HIERARCHY", 8, 8, 220);

    g.hierarchy = make_control(
        L"LISTBOX", L"",
        WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS,
        ID_SCENE_LIST, window
    );

    g.add_object_button = make_control(
        L"BUTTON", L"+ Add Object",
        BS_PUSHBUTTON, ID_ADD_OBJECT, window
    );

    g.new_scene_button = make_control(
        L"BUTTON", L"New Scene",
        BS_PUSHBUTTON, ID_NEW_SCENE, window
    );

    g.viewport = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        VIEWPORT_CLASS,
        L"",
        WS_CHILD | WS_VISIBLE,
        0, 0, 100, 100,
        window,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    add_label(window, L"INSPECTOR", 0, 8, 260);
    add_label(window, L"Object Name", 0, 30, 90);

    g.inspector_name = make_control(
        L"EDIT", L"",
        WS_BORDER | ES_AUTOHSCROLL,
        ID_OBJECT_NAME, window
    );

    const wchar_t* labels[9] = {
        L"Position X", L"Position Y", L"Position Z",
        L"Rotation X", L"Rotation Y", L"Rotation Z",
        L"Scale X", L"Scale Y", L"Scale Z"
    };

    for (int i = 0; i < 9; ++i) {
        HWND label = make_control(
            L"STATIC", labels[i], SS_LEFT, 2000 + i, window
        );

        g.fields[i] = make_control(
            L"EDIT", L"",
            WS_BORDER | ES_AUTOHSCROLL,
            ID_POS_X + i, window
        );

        (void)label;
    }

    g.apply_button = make_control(
        L"BUTTON", L"Apply Changes",
        BS_PUSHBUTTON, ID_APPLY, window
    );

    add_label(window, L"ASSET BROWSER", 8, 0, 200);

    g.asset_list = make_control(
        L"LISTBOX", L"",
        WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
        ID_ASSET_LIST, window
    );

    g.refresh_button = make_control(
        L"BUTTON", L"Refresh Assets",
        BS_PUSHBUTTON, ID_REFRESH_ASSETS, window
    );
}

LRESULT CALLBACK viewport_proc(
    HWND window,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    if (message == WM_PAINT) {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);

        RECT rect{};
        GetClientRect(window, &rect);

        HBRUSH background = CreateSolidBrush(RGB(34, 38, 48));
        FillRect(dc, &rect, background);
        DeleteObject(background);

        HPEN grid_pen = CreatePen(PS_SOLID, 1, RGB(53, 59, 72));
        HPEN old_pen = static_cast<HPEN>(SelectObject(dc, grid_pen));

        for (int x = 0; x < rect.right; x += 32) {
            MoveToEx(dc, x, 0, nullptr);
            LineTo(dc, x, rect.bottom);
        }

        for (int y = 0; y < rect.bottom; y += 32) {
            MoveToEx(dc, 0, y, nullptr);
            LineTo(dc, rect.right, y);
        }

        SelectObject(dc, old_pen);
        DeleteObject(grid_pen);

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(225, 230, 240));

        RECT text_rect{
            16, 16, rect.right - 16, rect.bottom - 16
        };

        const std::wstring info =
            L"SCENE VIEWPORT\n\n"
            L"Objects: " + std::to_wstring(g.visible_object_count) +
            L"\n\nSelect an object in the hierarchy to inspect it.";

        DrawTextW(
            dc, info.c_str(), -1, &text_rect,
            DT_LEFT | DT_TOP | DT_NOPREFIX
        );

        if (g.selected_object) {
            const std::wstring selected =
                L"Selected: " + widen(g.selected_object->name());

            RECT selected_rect{
                16, std::max(60, rect.bottom - 48),
                rect.right - 16, rect.bottom - 16
            };

            SetTextColor(dc, RGB(130, 200, 255));

            DrawTextW(
                dc, selected.c_str(), -1, &selected_rect,
                DT_LEFT | DT_SINGLELINE | DT_VCENTER
            );
        }

        EndPaint(window, &paint);
        return 0;
    }

    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK editor_proc(
    HWND window,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    switch (message) {
    case WM_CREATE:
        g.window = window;
        create_menu(window);
        create_editor_controls(window);

        if (g.engine.scenes().scene_count() == 0) {
            create_scene();
        }

        refresh_hierarchy();
        refresh_assets();
        return 0;

    case WM_SIZE:
        layout_controls(
            window,
            LOWORD(lparam),
            HIWORD(lparam)
        );
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case ID_FILE_NEW_SCENE:
        case ID_NEW_SCENE:
            create_scene();
            return 0;

        case ID_FILE_EXIT:
            DestroyWindow(window);
            return 0;

        case ID_ADD_OBJECT:
            create_object();
            return 0;

        case ID_APPLY:
            apply_inspector();
            return 0;

        case ID_REFRESH_ASSETS:
            refresh_assets();
            return 0;

        case ID_SCENE_LIST:
            if (HIWORD(wparam) == LBN_SELCHANGE) {
                const LRESULT index = SendMessageW(
                    g.hierarchy, LB_GETCURSEL, 0, 0
                );

                if (index != LB_ERR) {
                    const LRESULT id = SendMessageW(
                        g.hierarchy,
                        LB_GETITEMDATA,
                        static_cast<WPARAM>(index),
                        0
                    );

                    if (id != LB_ERR) {
                        select_object(static_cast<std::uint64_t>(id));
                    }
                }
            }
            return 0;

        case ID_HELP_ABOUT:
            MessageBoxW(
                window,
                L"Sao-2X Editor\n\n"
                L"Visual editor foundation\n"
                L"Neptune Corporation",
                L"About Sao-2X Editor",
                MB_OK | MB_ICONINFORMATION
            );
            return 0;

        default:
            break;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }

    return DefWindowProcW(window, message, wparam, lparam);
}

bool register_editor_classes(HINSTANCE instance) {
    WNDCLASSEXW viewport_class{};
    viewport_class.cbSize = sizeof(viewport_class);
    viewport_class.lpfnWndProc = viewport_proc;
    viewport_class.hInstance = instance;
    viewport_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    viewport_class.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    viewport_class.lpszClassName = VIEWPORT_CLASS;

    if (!RegisterClassExW(&viewport_class)) {
        return false;
    }

    WNDCLASSEXW editor_class{};
    editor_class.cbSize = sizeof(editor_class);
    editor_class.lpfnWndProc = editor_proc;
    editor_class.hInstance = instance;
    editor_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    editor_class.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    editor_class.lpszClassName = WINDOW_CLASS;
    editor_class.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    editor_class.hIconSm = editor_class.hIcon;

    return RegisterClassExW(&editor_class) != 0;
}

} // namespace

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE,
    PWSTR,
    int show_command
) {
    sao::EngineConfig config;
    config.application_name = "Sao-2X Editor";
    config.enable_console_logging = true;

    try {
        g.engine.initialize(config);
        g.initialized = true;

        g.assets = std::make_unique<sao::AssetPipeline>(
            &g.engine.audio()
        );

        if (!register_editor_classes(instance)) {
            MessageBoxW(
                nullptr,
                L"Could not register the editor window classes.",
                L"Sao-2X Editor",
                MB_OK | MB_ICONERROR
            );

            g.engine.shutdown();
            return 1;
        }

        HWND window = CreateWindowExW(
            0,
            WINDOW_CLASS,
            L"Sao-2X Editor",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            1440,
            900,
            nullptr,
            nullptr,
            instance,
            nullptr
        );

        if (!window) {
            MessageBoxW(
                nullptr,
                L"Could not create the editor window.",
                L"Sao-2X Editor",
                MB_OK | MB_ICONERROR
            );

            g.engine.shutdown();
            return 1;
        }

        ShowWindow(window, show_command);
        UpdateWindow(window);

        MSG message{};

        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

        g.assets.reset();
        g.engine.shutdown();
        g.initialized = false;

        return static_cast<int>(message.wParam);
    }
    catch (const std::exception& exception) {
        const std::wstring message = widen(exception.what());

        MessageBoxW(
            nullptr,
            message.c_str(),
            L"Sao-2X Editor Error",
            MB_OK | MB_ICONERROR
        );

        if (g.initialized) {
            g.assets.reset();
            g.engine.shutdown();
        }

        return 1;
    }
}
