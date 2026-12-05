#include "sao_editor/scene_hierarchy.hpp"

namespace sao_editor {

void SceneHierarchy::rebuild(sao::Scene* scene) {
    items_.clear();

    if (!scene) {
        return;
    }

    scene->visit_objects(
        [this](sao::GameObject& object) {
            int depth = 0;

            const sao::GameObject* parent = object.parent();

            while (parent) {
                ++depth;
                parent = parent->parent();
            }

            items_.push_back({
                &object,
                object.id(),
                object.name(),
                depth,
                object.is_active()
            });
        }
    );
}

const std::vector<HierarchyItem>&
SceneHierarchy::items() const noexcept {
    return items_;
}

sao::GameObject* SceneHierarchy::find(
    std::uint64_t id
) const noexcept {
    for (const auto& item : items_) {
        if (item.id == id) {
            return item.object;
        }
    }

    return nullptr;
}

}
