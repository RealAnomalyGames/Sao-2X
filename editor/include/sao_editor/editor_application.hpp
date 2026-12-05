#pragma once

#include "sao/engine.hpp"
#include "sao/assets/asset_pipeline.hpp"

#include "sao_editor/asset_browser.hpp"
#include "sao_editor/editor_layout.hpp"
#include "sao_editor/inspector.hpp"
#include "sao_editor/scene_hierarchy.hpp"
#include "sao_editor/scene_viewport.hpp"

#include <memory>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace sao_editor {

class EditorApplication {
public:
    EditorApplication() = default;
    ~EditorApplication();

    EditorApplication(const EditorApplication&) = delete;
    EditorApplication& operator=(const EditorApplication&) = delete;

    int run();

private:
    bool initialize_engine();
    void shutdown_engine();

#ifdef _WIN32
    bool create_window(HINSTANCE instance);
    void create_controls();
    void resize_controls();
    void refresh_hierarchy();
    void refresh_inspector();
    void refresh_assets();

    void select_hierarchy_item();
    void apply_inspector();
    void create_object();
    void delete_object();

    void show_about();

    static LRESULT CALLBACK window_proc(
        HWND window,
        UINT message,
        WPARAM wparam,
        LPARAM lparam
    );

    static LRESULT CALLBACK viewport_proc(
        HWND window,
        UINT message,
        WPARAM wparam,
        LPARAM lparam
    );

    LRESULT handle_message(
        UINT message,
        WPARAM wparam,
        LPARAM lparam
    );

    HWND window_ = nullptr;

    HWND hierarchy_control_ = nullptr;
    HWND viewport_control_ = nullptr;
    HWND inspector_name_ = nullptr;
    HWND inspector_name_label_ = nullptr;
    HWND inspector_labels_[9]{};
    HWND inspector_active_ = nullptr;
    HWND inspector_fields_[9]{};
    HWND assets_control_ = nullptr;
    HWND status_control_ = nullptr;

    EditorLayout layout_;

    static constexpr int ID_HIERARCHY = 1001;
    static constexpr int ID_ASSETS = 1002;
    static constexpr int ID_NAME = 1003;
    static constexpr int ID_ACTIVE = 1004;
    static constexpr int ID_APPLY = 1005;
    static constexpr int ID_ADD_OBJECT = 1006;
    static constexpr int ID_DELETE_OBJECT = 1007;
    static constexpr int ID_REFRESH_ASSETS = 1008;

    static constexpr int ID_POSITION_X = 1100;
    static constexpr int ID_POSITION_Y = 1101;
    static constexpr int ID_POSITION_Z = 1102;
    static constexpr int ID_ROTATION_X = 1103;
    static constexpr int ID_ROTATION_Y = 1104;
    static constexpr int ID_ROTATION_Z = 1105;
    static constexpr int ID_SCALE_X = 1106;
    static constexpr int ID_SCALE_Y = 1107;
    static constexpr int ID_SCALE_Z = 1108;
#endif

    sao::Engine engine_;
    std::unique_ptr<sao::AssetPipeline> asset_pipeline_;

    sao::Scene* active_scene_ = nullptr;

    SceneHierarchy hierarchy_;
    Inspector inspector_;
    AssetBrowser asset_browser_;
    SceneViewport viewport_;

    bool engine_initialized_ = false;
};

}
