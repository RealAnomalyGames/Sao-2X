#include "sao_editor/scene_viewport.hpp"

namespace sao_editor {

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

    return scene_->name() + " | " +
        std::to_string(scene_->object_count()) +
        " objects";
}

}
