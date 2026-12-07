#include "sao_editor/editor_application.hpp"

#include <algorithm>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32

namespace sao_editor {

namespace {

constexpr const char* EditorWindowClass = "Sao2XEditorWindow";
constexpr const char* ViewportWindowClass = "Sao2XEditorViewport";

constexpr int ID_NEW_SCENE = 2001;
constexpr int ID_EXIT = 2002;
constexpr int ID_ABOUT = 2003;

constexpr int EditorPadding = 8;

HWND create_control(
    HWND parent,
    const char* class_name,
    const char* text,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
) {
    return CreateWindowExA(
        0,
        class_name,
        text,
        WS_CHILD | WS_VISIBLE | style,
        x,
        y,
        width,
        height,
        parent,
        reinterpret_cast<HMENU>(
            static_cast<INT_PTR>(id)
        ),
        GetModuleHandleA(nullptr),
        nullptr
    );
}

std::string window_text(HWND control) {
    const int length = GetWindowTextLengthA(control);

    std::string result(
        static_cast<std::size_t>(length) + 1,
        '\0'
    );

    GetWindowTextA(
        control,
        result.data(),
        length + 1
    );

    result.resize(static_cast<std::size_t>(length));

    return result;
}

float read_float(HWND control, float fallback) {
    try {
        const std::string value = window_text(control);

        if (value.empty()) {
            return fallback;
        }

        std::size_t position = 0;
        const float result = std::stof(value, &position);

        if (position != value.size()) {
            return fallback;
        }

        return result;
    }
    catch (...) {
        return fallback;
    }
}

void set_float(HWND control, float value) {
    SetWindowTextA(
        control,
        std::to_string(value).c_str()
    );
}

void add_menu_item(
    HMENU menu,
    const char* label,
    UINT id
) {
    AppendMenuA(
        menu,
        MF_STRING,
        id,
        label
    );
}

}

EditorApplication::~EditorApplication() {
    shutdown_engine();
}

bool EditorApplication::initialize_engine() {
    try {
        sao::EngineConfig config;

        config.application_name = "Sao-2X Editor";
        config.enable_console_logging = true;

        engine_.initialize(config);
        engine_initialized_ = true;

        active_scene_ = &engine_.scenes().create_scene(
            "Main Scene"
        );

        engine_.scenes().set_active_scene("Main Scene");

        active_scene_->create_object("Camera");
        active_scene_->create_object("Directional Light");

        viewport_.set_scene(active_scene_);

        asset_pipeline_ = std::make_unique<sao::AssetPipeline>(
            &engine_.audio()
        );

        asset_browser_.set_pipeline(asset_pipeline_.get());

        hierarchy_.rebuild(active_scene_);

        return true;
    }
    catch (...) {
        shutdown_engine();
        return false;
    }
}

void EditorApplication::shutdown_engine() {
    asset_browser_.set_pipeline(nullptr);
    asset_pipeline_.reset();

    if (engine_initialized_) {
        engine_.shutdown();
        engine_initialized_ = false;
    }

    active_scene_ = nullptr;
}

int EditorApplication::run() {
    if (!initialize_engine()) {
        return 1;
    }

    const HINSTANCE instance = GetModuleHandleA(nullptr);

    if (!create_window(instance)) {
        shutdown_engine();
        return 1;
    }

    ShowWindow(window_, SW_SHOW);
    UpdateWindow(window_);

    MSG message{};

    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    shutdown_engine();

    return static_cast<int>(message.wParam);
}

bool EditorApplication::create_window(HINSTANCE instance) {
    WNDCLASSEXA window_class{};

    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = &EditorApplication::window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    window_class.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    window_class.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    window_class.lpszClassName = EditorWindowClass;

    if (!RegisterClassExA(&window_class) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    WNDCLASSEXA viewport_class{};

    viewport_class.cbSize = sizeof(viewport_class);
    viewport_class.style = CS_HREDRAW | CS_VREDRAW;
    viewport_class.lpfnWndProc = &EditorApplication::viewport_proc;
    viewport_class.hInstance = instance;
    viewport_class.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    viewport_class.hbrBackground =
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    viewport_class.lpszClassName = ViewportWindowClass;

    if (!RegisterClassExA(&viewport_class) &&
        GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    window_ = CreateWindowExA(
        0,
        EditorWindowClass,
        "Sao-2X Editor",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1440,
        900,
        nullptr,
        nullptr,
        instance,
        this
    );

    return window_ != nullptr;
}

void EditorApplication::create_controls() {
    HMENU menu_bar = CreateMenu();

    HMENU file_menu = CreatePopupMenu();
    add_menu_item(file_menu, "New Scene", ID_NEW_SCENE);
    AppendMenuA(file_menu, MF_SEPARATOR, 0, nullptr);
    add_menu_item(file_menu, "Exit", ID_EXIT);

    HMENU help_menu = CreatePopupMenu();
    add_menu_item(help_menu, "About Sao-2X Editor", ID_ABOUT);

    AppendMenuA(
        menu_bar,
        MF_POPUP,
        reinterpret_cast<UINT_PTR>(file_menu),
        "File"
    );

    AppendMenuA(
        menu_bar,
        MF_POPUP,
        reinterpret_cast<UINT_PTR>(help_menu),
        "Help"
    );

    SetMenu(window_, menu_bar);

    hierarchy_control_ = create_control(
        window_,
        "LISTBOX",
        "",
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT |
            WS_VSCROLL | WS_BORDER,
        0, 0, 100, 100,
        ID_HIERARCHY
    );

    viewport_control_ = CreateWindowExA(
        WS_EX_CLIENTEDGE,
        ViewportWindowClass,
        "",
        WS_CHILD | WS_VISIBLE,
        0, 0, 100, 100,
        window_,
        nullptr,
        GetModuleHandleA(nullptr),
        nullptr
    );

    SetWindowLongPtrA(
        viewport_control_,
        GWLP_USERDATA,
        reinterpret_cast<LONG_PTR>(this)
    );

viewport_.initialize(viewport_control_);

    assets_control_ = create_control(
        window_,
        "LISTBOX",
        "",
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT |
            WS_VSCROLL | WS_BORDER,
        0, 0, 100, 100,
        ID_ASSETS
    );

    inspector_name_ = create_control(
        window_,
        "EDIT",
        "",
        WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 100, 24,
        ID_NAME
    );

    inspector_name_label_ = create_control(
        window_,
        "STATIC",
        "Object Name",
        SS_LEFT,
        0, 0, 100, 20,
        0
    );

    inspector_active_ = create_control(
        window_,
        "BUTTON",
        "Active",
        BS_AUTOCHECKBOX,
        0, 0, 100, 24,
        ID_ACTIVE
    );

    const char* labels[9] = {
        "Position X", "Position Y", "Position Z",
        "Rotation X", "Rotation Y", "Rotation Z",
        "Scale X", "Scale Y", "Scale Z"
    };

    for (int i = 0; i < 9; ++i) {
        inspector_fields_[i] = create_control(
            window_,
            "EDIT",
            "",
            WS_BORDER | ES_AUTOHSCROLL,
            0, 0, 100, 24,
            ID_POSITION_X + i
        );

        inspector_labels_[i] = create_control(
            window_,
            "STATIC",
            labels[i],
            SS_LEFT,
            0, 0, 95, 22,
            0
        );

        (void)labels[i];
    }

    create_control(
        window_,
        "BUTTON",
        "Apply Changes",
        BS_PUSHBUTTON,
        0, 0, 120, 28,
        ID_APPLY
    );

    create_control(
        window_,
        "BUTTON",
        "Add Object",
        BS_PUSHBUTTON,
        0, 0, 100, 28,
        ID_ADD_OBJECT
    );

    create_control(
        window_,
        "BUTTON",
        "Delete Object",
        BS_PUSHBUTTON,
        0, 0, 110, 28,
        ID_DELETE_OBJECT
    );

    create_control(
        window_,
        "BUTTON",
        "Refresh Assets",
        BS_PUSHBUTTON,
        0, 0, 110, 28,
        ID_REFRESH_ASSETS
    );

    status_control_ = create_control(
        window_,
        "STATIC",
        "Ready",
        SS_LEFT,
        0, 0, 300, 22,
        0
    );

    refresh_hierarchy();
    refresh_inspector();
    refresh_assets();

    resize_controls();
}

void EditorApplication::resize_controls() {
    if (!window_) {
        return;
    }

    RECT client{};
    GetClientRect(window_, &client);

    const int width = client.right - client.left;
    const int height = client.bottom - client.top;

    layout_.calculate(width, height);

    const auto& h = layout_.hierarchy;
    const auto& v = layout_.viewport;
    const auto& i = layout_.inspector;
    const auto& a = layout_.assets;

    const int padding = EditorPadding;

    // Scene hierarchy.
    MoveWindow(
        hierarchy_control_,
        h.x + padding,
        h.y + 32,
        h.width - padding * 2,
        h.height - 80,
        TRUE
    );

    // Scene viewport.
    MoveWindow(
        viewport_control_,
        v.x + padding,
        v.y + padding,
        v.width - padding * 2,
        v.height - padding * 2,
        TRUE
    );

    // Inspector.
    const int inspector_x = i.x + padding;
    const int inspector_width = i.width - padding * 2;

    int y = i.y + 12;

    MoveWindow(
        inspector_name_label_,
        inspector_x,
        y,
        inspector_width,
        20,
        TRUE
    );

    y += 22;

    MoveWindow(
        inspector_name_,
        inspector_x,
        y,
        inspector_width,
        24,
        TRUE
    );

    y += 32;

    MoveWindow(
        inspector_active_,
        inspector_x,
        y,
        inspector_width,
        24,
        TRUE
    );

    y += 32;

    const char* labels[9] = {
        "Position X", "Position Y", "Position Z",
        "Rotation X", "Rotation Y", "Rotation Z",
        "Scale X", "Scale Y", "Scale Z"
    };

    for (int index = 0; index < 9; ++index) {
        MoveWindow(
            inspector_labels_[index],
            inspector_x,
            y,
            95,
            22,
            TRUE
        );

        MoveWindow(
            inspector_fields_[index],
            inspector_x + 100,
            y,
            inspector_width - 100,
            22,
            TRUE
        );

        y += 26;
    }

    HWND apply_button = GetDlgItem(window_, ID_APPLY);

    MoveWindow(
        apply_button,
        inspector_x,
        y + 5,
        inspector_width,
        28,
        TRUE
    );

    // Asset browser.
    MoveWindow(
        assets_control_,
        a.x + padding,
        a.y + 32,
        a.width - padding * 2,
        a.height - 62,
        TRUE
    );

    MoveWindow(
        GetDlgItem(window_, ID_REFRESH_ASSETS),
        a.x + padding,
        a.y + 5,
        110,
        24,
        TRUE
    );

    MoveWindow(
        GetDlgItem(window_, ID_ADD_OBJECT),
        h.x + padding,
        h.y + h.height - 34,
        100,
        26,
        TRUE
    );

    MoveWindow(
        GetDlgItem(window_, ID_DELETE_OBJECT),
        h.x + padding + 105,
        h.y + h.height - 34,
        110,
        26,
        TRUE
    );

    MoveWindow(
        status_control_,
        v.x + padding,
        a.y + a.height - 25,
        v.width - padding * 2,
        20,
        TRUE
    );

    viewport_.resize();

    if (viewport_control_) {
        InvalidateRect(viewport_control_, nullptr, TRUE);
    }
}

void EditorApplication::refresh_hierarchy() {
    if (!hierarchy_control_) {
        return;
    }

    hierarchy_.rebuild(active_scene_);

    SendMessageA(hierarchy_control_, LB_RESETCONTENT, 0, 0);

    for (const auto& item : hierarchy_.items()) {
        std::string label(
            static_cast<std::size_t>(item.depth) * 3,
            ' '
        );

        label += item.active ? "[+] " : "[-] ";
        label += item.name;

        SendMessageA(
            hierarchy_control_,
            LB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(label.c_str())
        );
    }

    if (active_scene_) {
        SetWindowTextA(
            status_control_,
            viewport_.status_text().c_str()
        );
    }

    InvalidateRect(window_, nullptr, TRUE);

    if (viewport_control_) {
        InvalidateRect(viewport_control_, nullptr, TRUE);
    }
}

void EditorApplication::refresh_inspector() {
    const InspectorData data = inspector_.read();

    SetWindowTextA(
        inspector_name_,
        data.name.c_str()
    );

    SendMessageA(
        inspector_active_,
        BM_SETCHECK,
        data.active ? BST_CHECKED : BST_UNCHECKED,
        0
    );

    const float values[9] = {
        data.position_x,
        data.position_y,
        data.position_z,
        data.rotation_x,
        data.rotation_y,
        data.rotation_z,
        data.scale_x,
        data.scale_y,
        data.scale_z
    };

    for (int i = 0; i < 9; ++i) {
        set_float(inspector_fields_[i], values[i]);
        EnableWindow(inspector_fields_[i], inspector_.selected() != nullptr);
    }

    EnableWindow(
        inspector_name_,
        inspector_.selected() != nullptr
    );

    EnableWindow(
        inspector_active_,
        inspector_.selected() != nullptr
    );

    EnableWindow(
        GetDlgItem(window_, ID_APPLY),
        inspector_.selected() != nullptr
    );
}

void EditorApplication::refresh_assets() {
    if (!assets_control_) {
        return;
    }

    SendMessageA(assets_control_, LB_RESETCONTENT, 0, 0);

    const std::string asset_directory =
        (std::filesystem::current_path() / "assets").string();

    const bool success = asset_browser_.refresh(asset_directory);

    for (const auto& asset : asset_browser_.assets()) {
        std::ostringstream line;

        line << asset.name
             << "  [" << asset.extension << "]";

        const std::string label = line.str();

        SendMessageA(
            assets_control_,
            LB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(label.c_str())
        );
    }

    std::string status;

    if (!success) {
        status = "Asset scan: " + asset_browser_.error();
    }
    else {
        status = "Assets: " +
            std::to_string(asset_browser_.assets().size()) +
            " found";
    }

    SetWindowTextA(status_control_, status.c_str());
}

void EditorApplication::select_hierarchy_item() {
    const LRESULT selection = SendMessageA(
        hierarchy_control_,
        LB_GETCURSEL,
        0,
        0
    );

    if (selection == LB_ERR) {
        inspector_.inspect(nullptr);
        refresh_inspector();
        return;
    }

    const auto& items = hierarchy_.items();

    const auto index = static_cast<std::size_t>(selection);

    if (index >= items.size()) {
        return;
    }

    inspector_.inspect(items[index].object);
    refresh_inspector();
}

void EditorApplication::apply_inspector() {
    if (!inspector_.selected()) {
        return;
    }

    InspectorData data = inspector_.read();

    data.name = window_text(inspector_name_);

    data.active = SendMessageA(
        inspector_active_,
        BM_GETCHECK,
        0,
        0
    ) == BST_CHECKED;

    float* values[9] = {
        &data.position_x,
        &data.position_y,
        &data.position_z,
        &data.rotation_x,
        &data.rotation_y,
        &data.rotation_z,
        &data.scale_x,
        &data.scale_y,
        &data.scale_z
    };

    for (int i = 0; i < 9; ++i) {
        *values[i] = read_float(
            inspector_fields_[i],
            *values[i]
        );
    }

    if (inspector_.apply(data)) {
        refresh_hierarchy();
        refresh_inspector();
    }
}

void EditorApplication::create_object() {
    if (!active_scene_) {
        return;
    }

    const std::string name =
        "GameObject " +
        std::to_string(active_scene_->object_count() + 1);

    sao::GameObject& object = active_scene_->create_object(name);

    inspector_.inspect(&object);

    refresh_hierarchy();
    refresh_inspector();
}

void EditorApplication::delete_object() {
    sao::GameObject* object = inspector_.selected();

    if (!object || !active_scene_) {
        return;
    }

    const std::uint64_t id = object->id();

    bool removed = false;

    if (sao::GameObject* parent = object->parent()) {
        removed = parent->destroy_child(id);
    }
    else {
        removed = active_scene_->destroy_object(id);
    }

    if (removed) {
        inspector_.inspect(nullptr);
        refresh_hierarchy();
        refresh_inspector();
    }
}

void EditorApplication::show_about() {
    MessageBoxA(
        window_,
        "Sao-2X Editor\n\n"
        "Visual editor foundation\n"
        "Neptune Corporation\n\n"
        "Powered by the Sao-2X Engine.",
        "About Sao-2X Editor",
        MB_OK | MB_ICONINFORMATION
    );
}

LRESULT CALLBACK EditorApplication::window_proc(
    HWND window,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    EditorApplication* application =
        reinterpret_cast<EditorApplication*>(
            GetWindowLongPtrA(window, GWLP_USERDATA)
        );

    if (message == WM_NCCREATE) {
        const auto* create =
            reinterpret_cast<CREATESTRUCTA*>(lparam);

        application = static_cast<EditorApplication*>(
            create->lpCreateParams
        );

        SetWindowLongPtrA(
            window,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(application)
        );

        application->window_ = window;
    }

    if (application) {
        return application->handle_message(
            message,
            wparam,
            lparam
        );
    }

    return DefWindowProcA(window, message, wparam, lparam);
}

LRESULT EditorApplication::handle_message(
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    switch (message) {
    case WM_CREATE:
        create_controls();
        return 0;

    case WM_SIZE:
        resize_controls();
        return 0;

    case WM_COMMAND: {
        const int id = LOWORD(wparam);
        const int notification = HIWORD(wparam);

        if (id == ID_HIERARCHY &&
            notification == LBN_SELCHANGE) {
            select_hierarchy_item();
            return 0;
        }

        switch (id) {
        case ID_NEW_SCENE: {
            const std::string name =
                "Scene " +
                std::to_string(engine_.scenes().scene_count() + 1);

            active_scene_ = &engine_.scenes().create_scene(name);
            engine_.scenes().set_active_scene(name);

            inspector_.inspect(nullptr);
            viewport_.set_scene(active_scene_);

            InvalidateRect(viewport_control_, nullptr, TRUE);

            refresh_hierarchy();
            refresh_inspector();

            return 0;
        }

        case ID_EXIT:
            DestroyWindow(window_);
            return 0;

        case ID_ABOUT:
            show_about();
            return 0;

        case ID_ADD_OBJECT:
            create_object();
            return 0;

        case ID_DELETE_OBJECT:
            delete_object();
            return 0;

        case ID_APPLY:
            apply_inspector();
            return 0;

        case ID_REFRESH_ASSETS:
            refresh_assets();
            return 0;

        default:
            break;
        }

        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }

    return DefWindowProcA(
        window_,
        message,
        wparam,
        lparam
    );
}


LRESULT CALLBACK EditorApplication::viewport_proc(
    HWND window,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
) {
    EditorApplication* application =
        reinterpret_cast<EditorApplication*>(
            GetWindowLongPtrA(window, GWLP_USERDATA)
        );

    switch (message) {
    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        if (application) {
            application->viewport_.resize();
        }

        InvalidateRect(window, nullptr, TRUE);
        return 0;

    case WM_LBUTTONDOWN:
        SetFocus(window);
        return 0;

    case WM_KEYDOWN:
        if (application) {
            if (wparam == '2') {
                application->viewport_.set_mode(
                    ViewportMode::TwoD
                );
            }
            else if (wparam == '3') {
                application->viewport_.set_mode(
                    ViewportMode::ThreeD
                );
            }
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);

        RECT bounds{};
        GetClientRect(window, &bounds);

        if (application) {
            application->viewport_.render();
        }

        if (!application ||
            !application->viewport_.initialized()) {
            HBRUSH background = CreateSolidBrush(
                RGB(35, 39, 48)
            );

            FillRect(dc, &bounds, background);
            DeleteObject(background);
        }

        // Draw the editor grid over the rendered 2D framebuffer.
        if (!application ||
            application->viewport_.mode() == ViewportMode::TwoD) {

            HPEN grid_pen = CreatePen(
                PS_SOLID,
                1,
                RGB(53, 59, 70)
            );

            HPEN previous_pen = static_cast<HPEN>(
                SelectObject(dc, grid_pen)
            );

            constexpr int grid_size = 32;

            for (int x = 0; x < bounds.right; x += grid_size) {
                MoveToEx(dc, x, 0, nullptr);
                LineTo(dc, x, bounds.bottom);
            }

            for (int y = 0; y < bounds.bottom; y += grid_size) {
                MoveToEx(dc, 0, y, nullptr);
                LineTo(dc, bounds.right, y);
            }

            SelectObject(dc, previous_pen);
            DeleteObject(grid_pen);
        }

        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(220, 225, 235));

        const char* title = "SCENE VIEWPORT";

        TextOutA(
            dc,
            16,
            14,
            title,
            static_cast<int>(
                std::char_traits<char>::length(title)
            )
        );

        const char* description =
            application &&
            application->viewport_.mode() == ViewportMode::ThreeD
                ? "3D View | Press 2 for 2D"
                : "2D View | Press 3 for 3D";

        TextOutA(
            dc,
            16,
            38,
            description,
            static_cast<int>(
                std::char_traits<char>::length(description)
            )
        );

        EndPaint(window, &paint);
        return 0;
    }

    default:
        break;
    }

    return DefWindowProcA(
        window,
        message,
        wparam,
        lparam
    );
}

} // namespace sao_editor

#else

namespace sao_editor {

EditorApplication::~EditorApplication() {
    shutdown_engine();
}

bool EditorApplication::initialize_engine() {
    return false;
}

void EditorApplication::shutdown_engine() {
    viewport_.shutdown();

    asset_browser_.set_pipeline(nullptr);
    asset_pipeline_.reset();

    if (engine_initialized_) {
        engine_.shutdown();
        engine_initialized_ = false;
    }

    active_scene_ = nullptr;
}

int EditorApplication::run() {
    return 1;
}

}

#endif
