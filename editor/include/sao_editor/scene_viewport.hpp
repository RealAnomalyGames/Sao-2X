#pragma once

#include "sao/scene/scene.hpp"

#include <cstddef>
#include <string>

namespace sao_editor {

class SceneViewport {
public:
    void set_scene(sao::Scene* scene) noexcept;

    sao::Scene* scene() const noexcept;

    std::size_t object_count() const noexcept;

    std::string status_text() const;

private:
    sao::Scene* scene_ = nullptr;
};

}
