#include "sao/scene/scene_manager.hpp"

#include <stdexcept>

namespace sao {

SceneManager::~SceneManager() {
    clear();
}

Scene& SceneManager::create_scene(const std::string& name) {
    if (name.empty()) {
        throw std::invalid_argument(
            "Scene name cannot be empty."
        );
    }

    if (has_scene(name)) {
        throw std::runtime_error(
            "A scene with this name already exists: " + name
        );
    }

    auto scene = std::make_unique<Scene>(name);
    Scene& result = *scene;

    scenes_.emplace(name, std::move(scene));

    return result;
}

bool SceneManager::remove_scene(const std::string& name) {
    auto it = scenes_.find(name);

    if (it == scenes_.end()) {
        return false;
    }

    if (active_scene_name_ == name) {
        it->second->deactivate();
        active_scene_name_.clear();
    }

    scenes_.erase(it);
    return true;
}

bool SceneManager::set_active_scene(const std::string& name) {
    auto it = scenes_.find(name);

    if (it == scenes_.end()) {
        return false;
    }

    if (active_scene_name_ == name) {
        return true;
    }

    if (Scene* current = active_scene()) {
        current->deactivate();
    }

    active_scene_name_ = name;
    it->second->activate();

    return true;
}

Scene* SceneManager::active_scene() noexcept {
    if (active_scene_name_.empty()) {
        return nullptr;
    }

    return get_scene(active_scene_name_);
}

const Scene* SceneManager::active_scene() const noexcept {
    if (active_scene_name_.empty()) {
        return nullptr;
    }

    return get_scene(active_scene_name_);
}

Scene* SceneManager::get_scene(const std::string& name) noexcept {
    auto it = scenes_.find(name);
    return it == scenes_.end() ? nullptr : it->second.get();
}

const Scene* SceneManager::get_scene(
    const std::string& name
) const noexcept {
    auto it = scenes_.find(name);
    return it == scenes_.end() ? nullptr : it->second.get();
}

bool SceneManager::has_scene(const std::string& name) const noexcept {
    return scenes_.find(name) != scenes_.end();
}

std::size_t SceneManager::scene_count() const noexcept {
    return scenes_.size();
}

void SceneManager::update(float delta_time) {
    if (Scene* scene = active_scene()) {
        scene->update(delta_time);
    }
}

void SceneManager::clear() noexcept {
    for (auto& entry : scenes_) {
        entry.second->deactivate();
    }

    scenes_.clear();
    active_scene_name_.clear();
}

} // namespace sao
