
#pragma once

#include "sao/scene/scene.hpp"
#include "sao/rendering/renderer2d.hpp"
#include "sao/rendering/renderer3d.hpp"

#include <cstddef>
#include <memory>
#include <string>

namespace sao_editor {

enum class ViewportMode {
    TwoD,
    ThreeD
};

class SceneViewport {
public:
    SceneViewport() = default;
    ~SceneViewport() = default;

    SceneViewport(const SceneViewport&) = delete;
    SceneViewport& operator=(const SceneViewport&) = delete;

    bool initialize(void* native_handle);
    void shutdown() noexcept;

    void resize();
    void render();

    void set_mode(ViewportMode mode) noexcept;
    ViewportMode mode() const noexcept;

    bool initialized() const noexcept;

    void set_scene(sao::Scene* scene) noexcept;
    sao::Scene* scene() const noexcept;

    std::size_t object_count() const noexcept;
    std::string status_text() const;

private:
    void* native_handle_ = nullptr;

    std::unique_ptr<sao::Window> window_;
    std::unique_ptr<sao::Renderer2D> renderer2d_;
    std::unique_ptr<sao::Renderer3D> renderer3d_;

    sao::Scene* scene_ = nullptr;

    ViewportMode mode_ = ViewportMode::TwoD;
};

}
