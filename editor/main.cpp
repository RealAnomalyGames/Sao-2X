#include "sao/engine.hpp"
#include "sao/config.hpp"
#include "sao/scene/scene.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/assets/asset_pipeline.hpp"

#include <memory>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdio>

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace {

constexpr int ID_HIERARCHY = 1001;
constexpr int ID_ASSETS = 1002;
constexpr int ID_ADD_OBJECT = 1003;
constexpr int ID_DELETE_OBJECT = 1004;
constexpr int ID_APPLY_TRANSFORM = 1005;
constexpr int ID_NAME = 1010;
constexpr int ID_POS_X = 1011;
constexpr int ID_POS_Y = 1012;
constexpr int ID_POS_Z = 1013;
constexpr int ID_ROT_X = 1014;
constexpr int ID_ROT_Y = 1015;
constexpr int ID_ROT_Z = 1016;
constexpr int ID_SCALE_X = 1017;
constexpr int ID_SCALE_Y = 1018;
constexpr int ID_SCALE_Z = 1019;

HINSTANCE g_instance = nullptr;
HWND g_window = nullptr;
HWND g_hierarchy = nullptr;
HWND g_assets = nullptr;
HWND g_name = nullptr;
HWND g_fields[9]{};
HWND g_status = nullptr;

std::unique_ptr<sao::Engine> g_engine;
std::unique_ptr<sao::AssetPipeline> g_asset_pipeline;

std::vector<std::uint64_t> g_object_ids;
std::vector<sao::AssetMetadata> g_asset_entries;

sao::Scene* active_scene() {
    return g_engine ? g_engine->scenes().active_scene() : nullptr;
}

sao::GameObject* selected_object() {
    if (!g_hierarchy) {
        return nullptr;
    }

    const int index = static_cast<int>(
        SendMessageA(g_hierarchy, LB_GETCURSEL, 0, 0)
    );

    if (index < 0 || static_cast<std::size_t>(index) >= g_object_ids.size()) {
        return nullptr;
    }

    sao::Scene* scene = active_scene();
    return scene ? scene->find_object(g_object_ids[index]) : nullptr;
}

void set_status(const std::string& message) {
    if (g_status) {
        SetWindowTextA(g_status, message.c_str());
    }
}

HWND create_control(
    const char* class_name,
    const char* text,
    DWORD style,
    int id,
    HWND parent
) {
    return CreateWindowExA(
        0,
        class_name,
        text,
        WS_CHILD | WS_VISIBLE | style,
        0, 0, 100, 24,
        parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        g_instance,
        nullptr
    );
}

void set_control_text(HWND control, const std::string& value) {
    if (control) {
        SetWindowTextA(control, value.c_str());
    }
}

std::string get_control_text(HWND control) {
    char buffer[256]{};
    GetWindowTextA(control, buffer, sizeof(buffer));
    return buffer;
}

float read_float(HWND control, float fallback) {
    const std::string value = get_control_text(control);
    if (value.empty()) {
        return fallback;
    }

    char* end = nullptr;
    const float result = std::strtof(value.c_str(), &end);

    return end == value.c_str() ? fallback : result;
}

std::string format_float(float value) {
    char buffer[64]{};
    std::snprintf(buffer, sizeof(buffer), "%.3f", value);
    return buffer;
}

void refresh_hierarchy() {
    if (!g_hierarchy) {
        return;
    }

    SendMessageA(g_hierarchy, LB_RESETCONTENT, 0, 0);
    g_object_ids.clear();

    sao::Scene* scene = active_scene();
    if (!scene) {
        return;
    }

    scene->visit_objects([](sao::GameObject& object) {
        g_object_ids.push_back(object.id());

        const std::string label =
            object.name() + "  [" + std::to_string(object.id()) + "]";

        SendMessageA(
            g_hierarchy,
            LB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(label.c_str())
        );
    });

    if (!g_object_ids.empty()) {
        SendMessageA(g_hierarchy, LB_SETCURSEL, 0, 0);
    }
}

void refresh_inspector() {
    sao::GameObject* object = selected_object();

    if (!object) {
        set_control_text(g_name, "");
        for (HWND field : g_fields) {
            set_control_text(field, "");
        }
        return;
    }

    set_control_text(g_name, object->name());

    const sao::Transform& transform = object->transform();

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
        set_control_text(g_fields[i], format_float(values[i]));
    }
}

void refresh_assets() {
    if (!g_assets || !g_asset_pipeline) {
        return;
    }

    SendMessageA(g_assets, LB_RESETCONTENT, 0, 0);
    g_asset_entries = g_asset_pipeline->scan("assets", true);

    for (const auto& asset : g_asset_entries) {
        std::string type;

        switch (asset.type) {
        case sao::AssetType::Texture: type = "Texture"; break;
        case sao::AssetType::Audio: type = "Audio"; break;
        case sao::AssetType::Model: type = "Model"; break;
        case sao::AssetType::Font: type = "Font"; break;
        case sao::AssetType::Material: type = "Material"; break;
        case sao::AssetType::Binary: type = "Binary"; break;
        default: type = "Unknown"; break;
        }

        const std::string label = asset.name + "  (" + type + ")";

        SendMessageA(
            g_assets,
            LB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(label.c_str())
        );
    }

    if (g_asset_entries.empty()) {
        SendMessageA(
            g_assets,
            LB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>("No assets found in ./assets")
        );
    }
}

void add_object() {
    sao::Scene* scene = active_scene();

    if (!scene) {
        set_status("There is no active scene.");
        return;
    }

    const std::string name =
        "GameObject " + std::to_string(scene->object_count() + 1);

    scene->create_object(name);

    refresh_hierarchy();

    if (!g_object_ids.empty()) {
        SendMessageA(
            g_hierarchy,
            LB_SETCURSEL,
            static_cast<WPARAM>(g_object_ids.size() - 1),
            0
        );
    }

    refresh_inspector();
    set_status("Created a new GameObject.");
}

void delete_object() {
    sao::Scene* scene = active_scene();
    sao::GameObject* object = selected_object();

    if (!scene || !object) {
        set_status("Select an object to delete.");
        return;
    }

    const std::uint64_t id = object->id();

    if (scene->destroy_object(id)) {
        refresh_hierarchy();
        refresh_inspector();
        set_status("Object deleted.");
    } else {
        set_status("Could not delete the selected object.");
    }
}

void apply_transform() {
    sao::GameObject* object = selected_object();

    if (!object) {
        set_status("Select an object before editing its properties.");
        return;
    }

    object->set_name(get_control_text(g_name));

    sao::Transform& transform = object->transform();

    transform.position.x = read_float(g_fields[0], transform.position.x);
    transform.position.y = read_float(g_fields[1], transform.position.y);
    transform.position.z = read_float(g_fields[2], transform.position.z);

    transform.rotation.x = read_float(g_fields[3], transform.rotation.x);
    transform.rotation.y = read_float(g_fields[4], transform.rotation.y);
    transform.rotation.z = read_float(g_fields[5], transform.rotation.z);

    transform.scale.x = read_float(g_fields[6], transform.scale.x);
    transform.scale.y = read_float(g_fields[7], transform.scale.y);
    transform.scale.z = read_float(g_fields[8], transform.scale.z);

    refresh_hierarchy();
    set_status("Object properties updated.");
}

void create_menu(HWND window) {
    HMENU menu_bar = CreateMenu();
    HMENU file_menu = CreatePopupMenu();
    HMENU scene_menu = CreatePopupMenu();

    AppendMenuA(file_menu, MF_STRING, 2001, "Refresh Assets");
    AppendMenuA(file_menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(file_menu, MF_STRING, 2002, "Exit");

    AppendMenuA(scene_menu, MF_STRING, ID_ADD_OBJECT, "Add GameObject");
    AppendMenuA(scene_menu, MF_STRING, ID_DELETE_OBJECT, "Delete Selected");

    AppendMenuA(menu_bar, MF_POPUP, reinterpret_cast<UINT_PTR>(file_menu), "File");
    AppendMenuA(menu_bar, MF_POPUP, reinterpret_cast<UINT_PTR>(scene_menu), "Scene");

    SetMenu(window, menu_bar);
}

void create_editor_controls(HWND window) {
    create_control("STATIC", "SCENE HIERARCHY", 0, 0, window);

    g_hierarchy = create_control(
        "LISTBOX",
        "",
        WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS,
        ID_HIERARCHY,
        window
    );

    create_control("BUTTON", "Add Object", BS_PUSHBUTTON, ID_ADD_OBJECT, window);
    create_control("BUTTON", "Delete Object", BS_PUSHBUTTON, ID_DELETE_OBJECT, window);

    create_control("STATIC", "INSPECTOR", 0, 0, window);
    create_control("STATIC", "Name", 0, 0, window);

    g_name = create_control(
        "EDIT",
        "",
        WS_BORDER | ES_AUTOHSCROLL,
        ID_NAME,
        window
    );

    const char* labels[9] = {
        "Position X", "Position Y", "Position Z",
        "Rotation X", "Rotation Y", "Rotation Z",
        "Scale X", "Scale Y", "Scale Z"
    };

    for (int i = 0; i < 9; ++i) {
        create_control("STATIC", labels[i], 0, 0, window);

        g_fields[i] = create_control(
            "EDIT",
            "",
            WS_BORDER | ES_AUTOHSCROLL,
            ID_POS_X + i,
            window
        );
    }

    create_control(
        "BUTTON",
        "Apply Changes",
        BS_PUSHBUTTON,
        ID_APPLY_TRANSFORM,
        window
    );

    create_control("STATIC", "ASSET BROWSER", 0, 0, window);

    g_assets = create_control(
        "LISTBOX",
        "",
        WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS,
        ID_ASSETS,
        window
    );

    g_status = create_control("STATIC", "Ready", SS_LEFT, 0, window);
}

void layout_controls(HWND window) {
    RECT client{};
    GetClientRect(window, &client);

    const int width = client.right;
    const int height = client.bottom;

    constexpr int margin = 10;
    constexpr int left_width = 220;
    constexpr int right_width = 260;
    constexpr int asset_height = 150;
    constexpr int button_height = 26;

    const int center_left = margin + left_width + margin;
    const int right_left = width - right_width - margin;
    const int center_width = right_left - center_left - margin;
    const int bottom = height - asset_height - margin - 24;

    // Hierarchy panel.
    MoveWindow(GetDlgItem(window, 0), margin, margin, left_width, 22, TRUE);
    MoveWindow(g_hierarchy, margin, 35, left_width, bottom - 95, TRUE);

    MoveWindow(
        GetDlgItem(window, ID_ADD_OBJECT),
        margin, bottom - 52, left_width, button_height, TRUE
    );

    MoveWindow(
        GetDlgItem(window, ID_DELETE_OBJECT),
        margin, bottom - 22, left_width, button_height, TRUE
    );

    // Inspector panel.
    MoveWindow(
        GetDlgItem(window, 0),
        right_left, margin, right_width, 22, TRUE
    );

    MoveWindow(
        g_name,
        right_left + 90, 38, right_width - 100, 24, TRUE
    );

    int y = 76;

    for (int i = 0; i < 9; ++i) {
        MoveWindow(
            GetDlgItem(window, ID_POS_X + i),
            right_left + 90, y, right_width - 100, 23, TRUE
        );

        // The labels are created as static controls without IDs.
        // Their positions are assigned in creation order below.
        y += 30;
    }

    MoveWindow(
        GetDlgItem(window, ID_APPLY_TRANSFORM),
        right_left, y + 4, right_width, button_height, TRUE
    );

    // Asset browser.
    MoveWindow(
        g_assets,
        center_left,
        height - asset_height - 30,
        width - center_left - right_width - 2 * margin,
        asset_height,
        TRUE
    );

    MoveWindow(
        g_status,
        margin,
        height - 22,
        width - 2 * margin,
        20,
        TRUE
    );

    InvalidateRect(window, nullptr, TRUE);
}

void draw_viewport(HDC dc, const RECT& client) {
    const int left = 240;
    const int right = client.right - 280;
    const int top = 10;
    const int bottom = client.bottom - 180;

    if (right <= left || bottom <= top) {
        return;
    }

    RECT viewport{left, top, right, bottom};

    HBRUSH background = CreateSolidBrush(RGB(35, 39, 48));
    FillRect(dc, &viewport, background);
    DeleteObject(background);

    HPEN grid_pen = CreatePen(PS_SOLID, 1, RGB(53, 59, 70));
    HPEN old_pen = static_cast<HPEN>(SelectObject(dc, grid_pen));

    for (int x = left + 20; x < right; x += 20) {
        MoveToEx(dc, x, top, nullptr);
        LineTo(dc, x, bottom);
    }

    for (int y = top + 20; y < bottom; y += 20) {
        MoveToEx(dc, left, y, nullptr);
        LineTo(dc, right, y);
    }

    SelectObject(dc, old_pen);
    DeleteObject(grid_pen);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(220, 225, 235));

    const char* title = "SCENE VIEWPORT";
    TextOutA(dc, left + 12, top + 10, title, lstrlenA(title));

    const char* description =
        "Viewport foundation - scene rendering and manipulation will be added in a later milestone.";

    TextOutA(
        dc,
        left + 12,
        top + 34,
        description,
        lstrlenA(description)
    );

    const int center_x = (left + right) / 2;
    const int center_y = (top + bottom) / 2;

    HPEN axis_x = CreatePen(PS_SOLID, 2, RGB(190, 75, 75));
    HPEN axis_y = CreatePen(PS_SOLID, 2, RGB(75, 175, 105));

    old_pen = static_cast<HPEN>(SelectObject(dc, axis_x));
    MoveToEx(dc, center_x - 80, center_y, nullptr);
    LineTo(dc, center_x + 80, center_y);

    SelectObject(dc, axis_y);
    MoveToEx(dc, center_x, center_y - 80, nullptr);
    LineTo(dc, center_x, center_y + 80);

    SelectObject(dc, old_pen);
    DeleteObject(axis_x);
    DeleteObject(axis_y);
}

LRESULT CALLBACK editor_window_proc(
    HWND window,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    switch (message) {
    case WM_CREATE:
        create_editor_controls(window);
        create_menu(window);
        refresh_hierarchy();
        refresh_assets();
        return 0;

    case WM_SIZE:
        layout_controls(window);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);

        RECT client{};
        GetClientRect(window, &client);

        HBRUSH background = CreateSolidBrush(RGB(27, 30, 37));
        FillRect(dc, &client, background);
        DeleteObject(background);

        draw_viewport(dc, client);

        EndPaint(window, &paint);
        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD(wparam);
        const int notification = HIWORD(wparam);

        if (id == ID_HIERARCHY && notification == LBN_SELCHANGE) {
            refresh_inspector();
            return 0;
        }

        if (id == ID_ADD_OBJECT) {
            add_object();
            return 0;
        }

        if (id == ID_DELETE_OBJECT) {
            delete_object();
            return 0;
        }

        if (id == ID_APPLY_TRANSFORM) {
            apply_transform();
            return 0;
        }

        if (id == 2001) {
            refresh_assets();
            set_status("Asset browser refreshed.");
            return 0;
        }

        if (id == 2002) {
            DestroyWindow(window);
            return 0;
        }

        return 0;
    }

    case WM_DESTROY:
        if (g_engine) {
            g_engine->shutdown();
        }
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(window, message, wparam, lparam);
}

bool initialize_engine() {
    g_engine = std::make_unique<sao::Engine>();

    sao::EngineConfig config;
    config.application_name = "Sao-2X Editor";
    config.enable_console_logging = true;

    g_engine->initialize(config);

    sao::Scene& scene = g_engine->scenes().create_scene("Main Scene");
    g_engine->scenes().set_active_scene(scene.name());

    g_asset_pipeline = std::make_unique<sao::AssetPipeline>(
        &g_engine->audio()
    );

    return g_engine->is_initialized();
}

} // namespace

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int show_command
) {
    g_instance = instance;

    if (!initialize_engine()) {
        MessageBoxA(
            nullptr,
            "Sao-2X could not initialize.",
            "Sao-2X Editor",
            MB_OK | MB_ICONERROR
        );
        return 1;
    }

    WNDCLASSA window_class{};
    window_class.lpfnWndProc = editor_window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = "Sao2XEditorWindow";
    window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    window_class.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassA(&window_class)) {
        return 1;
    }

    g_window = CreateWindowExA(
        0,
        window_class.lpszClassName,
        "Sao-2X Editor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1280,
        800,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!g_window) {
        return 1;
    }

    ShowWindow(g_window, show_command);
    UpdateWindow(g_window);

    MSG message{};

    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    g_asset_pipeline.reset();
    g_engine.reset();

    return static_cast<int>(message.wParam);
}

#else

#include <iostream>

int main() {
    std::cout
        << "Sao-2X Editor's graphical interface is currently "
        << "available on Windows only.\n";

    return 0;
}

#endif
