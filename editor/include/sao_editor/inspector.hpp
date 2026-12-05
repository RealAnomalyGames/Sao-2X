#pragma once

#include "sao/scene/game_object.hpp"

#include <string>

namespace sao_editor {

struct InspectorData {
    std::string name;

    float position_x = 0.0f;
    float position_y = 0.0f;
    float position_z = 0.0f;

    float rotation_x = 0.0f;
    float rotation_y = 0.0f;
    float rotation_z = 0.0f;

    float scale_x = 1.0f;
    float scale_y = 1.0f;
    float scale_z = 1.0f;

    bool active = true;
};

class Inspector {
public:
    void inspect(sao::GameObject* object) noexcept;

    sao::GameObject* selected() const noexcept;

    InspectorData read() const;

    bool apply(const InspectorData& data);

private:
    sao::GameObject* selected_ = nullptr;
};

}
