#include "sao_editor/inspector.hpp"

namespace sao_editor {

void Inspector::inspect(sao::GameObject* object) noexcept {
    selected_ = object;
}

sao::GameObject* Inspector::selected() const noexcept {
    return selected_;
}

InspectorData Inspector::read() const {
    InspectorData data;

    if (!selected_) {
        return data;
    }

    const auto& transform = selected_->transform();

    data.name = selected_->name();

    data.position_x = transform.position.x;
    data.position_y = transform.position.y;
    data.position_z = transform.position.z;

    data.rotation_x = transform.rotation.x;
    data.rotation_y = transform.rotation.y;
    data.rotation_z = transform.rotation.z;

    data.scale_x = transform.scale.x;
    data.scale_y = transform.scale.y;
    data.scale_z = transform.scale.z;

    data.active = selected_->is_active();

    return data;
}

bool Inspector::apply(const InspectorData& data) {
    if (!selected_) {
        return false;
    }

    selected_->set_name(data.name);
    selected_->set_active(data.active);

    auto& transform = selected_->transform();

    transform.position = {
        data.position_x,
        data.position_y,
        data.position_z
    };

    transform.rotation = {
        data.rotation_x,
        data.rotation_y,
        data.rotation_z
    };

    transform.scale = {
        data.scale_x,
        data.scale_y,
        data.scale_z
    };

    return true;
}

}
