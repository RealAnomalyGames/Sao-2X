
#include "sao_editor/scene_viewport.hpp"

#include "sao/window.hpp"
#include "sao/rendering/camera3d.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#endif

namespace sao_editor {

#ifdef _WIN32

namespace {

class ViewportWindowAdapter final : public sao::Window {
public:
    explicit ViewportWindowAdapter(HWND handle)
        : handle_(handle) {
    }

    void show() override {
        // The editor owns the viewport's visibility.
    }

    void hide() override {
        // The editor owns the viewport's visibility.
    }

    void close() override {
        // Never destroy the editor's child HWND.
    }

    void poll_events() override {
        // The editor's main message loop handles events.
    }

    void set_title(const std::string&) override {
        // A child viewport does not need a window title.
    }

    void set_size(int, int) override {
        // The editor layout controls the viewport dimensions.
    }

    bool is_open() const noexcept override {
        return handle_ && IsWindow(handle_);
    }

    bool is_visible() const noexcept override {
        return is_open() && IsWindowVisible(handle_);
    }

    sao::WindowSize size() const noexcept override {
        if (!is_open()) {
            return {};
        }

        RECT rectangle{};

        if (!GetClientRect(handle_, &rectangle)) {
            return {};
        }

        return {
            rectangle.right - rectangle.left,
            rectangle.bottom - rectangle.top
        };
    }

    void present_framebuffer(
        const std::uint32_t* pixels,
        int width,
        int height
    ) override {
        if (!is_open() || !pixels || width <= 0 || height <= 0) {
            return;
        }

        HDC dc = GetDC(handle_);

        if (!dc) {
            return;
        }

        BITMAPINFO bitmap_info{};

        bitmap_info.bmiHeader.biSize =
            sizeof(BITMAPINFOHEADER);

        bitmap_info.bmiHeader.biWidth = width;
        bitmap_info.bmiHeader.biHeight = -height;
        bitmap_info.bmiHeader.biPlanes = 1;
        bitmap_info.bmiHeader.biBitCount = 32;
        bitmap_info.bmiHeader.biCompression = BI_RGB;

        const sao::WindowSize client_size = size();

        if (client_size.width > 0 && client_size.height > 0) {
            StretchDIBits(
                dc,
                0,
                0,
                client_size.width,
                client_size.height,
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

        ReleaseDC(handle_, dc);
    }

    HWND native_handle() const noexcept {
        return handle_;
    }

private:
    HWND handle_ = nullptr;
};

}

#endif

bool SceneViewport::initialize(void* native_handle) {
#ifdef _WIN32
    HWND handle = static_cast<HWND>(native_handle);

    if (!handle || !IsWindow(handle)) {
        return false;
    }

    shutdown();

    try {
        native_handle_ = handle;

        window_ = std::make_unique<ViewportWindowAdapter>(
            handle
        );

        renderer2d_ = std::make_unique<sao::Renderer2D>();

        renderer2d_->initialize(*window_);

        renderer3d_ = std::make_unique<sao::Renderer3D>(
            *window_
        );

        resize();

        return true;
    }
    catch (...) {
        shutdown();
        return false;
    }
#else
    (void)native_handle;
    return false;
#endif
}

void SceneViewport::shutdown() noexcept {
    renderer3d_.reset();
    renderer2d_.reset();
    window_.reset();

    native_handle_ = nullptr;
}

void SceneViewport::resize() {
    if (!window_ || !renderer2d_) {
        return;
    }

    const sao::WindowSize dimensions = window_->size();

    if (dimensions.width <= 0 || dimensions.height <= 0) {
        return;
    }

    renderer2d_->resize(
        dimensions.width,
        dimensions.height
    );

    // Renderer3D reads the current Window dimensions at begin_frame().
}

void SceneViewport::render() {
    if (!window_ || !window_->is_open()) {
        return;
    }

    const sao::WindowSize dimensions = window_->size();

    if (dimensions.width <= 0 || dimensions.height <= 0) {
        return;
    }

    if (mode_ == ViewportMode::TwoD) {
        if (!renderer2d_) {
            return;
        }

        renderer2d_->begin_frame();
        renderer2d_->end_frame();
        return;
    }

    if (!renderer3d_) {
        return;
    }

    sao::Camera3D camera;

    renderer3d_->begin_frame(camera);
    renderer3d_->end_frame();
}

void SceneViewport::set_mode(ViewportMode mode) noexcept {
    mode_ = mode;

#ifdef _WIN32
    HWND handle = static_cast<HWND>(native_handle_);

    if (handle && IsWindow(handle)) {
        InvalidateRect(handle, nullptr, TRUE);
    }
#endif
}

ViewportMode SceneViewport::mode() const noexcept {
    return mode_;
}

bool SceneViewport::initialized() const noexcept {
    return window_ != nullptr &&
           renderer2d_ != nullptr &&
           renderer3d_ != nullptr;
}

void SceneViewport::set_scene(sao::Scene* scene) noexcept {
    scene_ = scene;
}

sao::Scene* SceneViewport::scene() const noexcept {
    return scene_;
}

std::size_t SceneViewport::object_count() const noexcept {
    return scene_ ? scene_->object_count() : 0;
}

std::string SceneViewport::status_text() const {
    if (!scene_) {
        return "No scene loaded";
    }

    const char* mode_name =
        mode_ == ViewportMode::TwoD ? "2D" : "3D";

    return scene_->name() + " | " +
        std::to_string(scene_->object_count()) +
        " objects | " + mode_name + " View";
}

}
