#pragma once

#include "sao/scene/scene.hpp"
#include "sao/window.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace sao_editor {

struct HierarchyItem {
    sao::GameObject* object = nullptr;
    std::uint64_t id = 0;
    std::string name;
    int depth = 0;
    bool active = true;
};

class SceneHierarchy {
public:
    void rebuild(sao::Scene* scene);

    const std::vector<HierarchyItem>& items() const noexcept;

    sao::GameObject* find(std::uint64_t id) const noexcept;

private:
    std::vector<HierarchyItem> items_;
};

}
