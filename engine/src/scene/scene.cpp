#include "sao/scene/scene.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace sao {

Scene::Scene(std::string name)
    : name_(std::move(name)) {
    if (name_.empty()) {
        throw std::invalid_argument(
            "Scene name cannot be empty."
        );
    }
}

Scene::~Scene() {
    clear();
}

const std::string& Scene::name() const noexcept {
    return name_;
}

bool Scene::is_active() const noexcept {
    return active_;
}

GameObject& Scene::create_object(const std::string& name) {
    auto object = std::make_unique<GameObject>(name);

    if (initialized_) {
        object->initialize();
    }

    GameObject& result = *object;
    objects_.push_back(std::move(object));

    return result;
}

bool Scene::destroy_object(std::uint64_t id) {
    for (auto it = objects_.begin(); it != objects_.end(); ++it) {
        if ((*it)->id() == id) {
            (*it)->destroy();
            objects_.erase(it);
            return true;
        }

        if ((*it)->find_child(id)) {
            // Child destruction is handled by removing it from
            // its parent's owned child collection in a future
            // hierarchy-management extension.
            return false;
        }
    }

    return false;
}

GameObject* Scene::find_object(std::uint64_t id) noexcept {
    for (auto& object : objects_) {
        if (object->id() == id) {
            return object.get();
        }

        if (auto* child = object->find_child(id)) {
            return child;
        }
    }

    return nullptr;
}

const GameObject* Scene::find_object(
    std::uint64_t id
) const noexcept {
    for (const auto& object : objects_) {
        if (object->id() == id) {
            return object.get();
        }

        if (const auto* child = object->find_child(id)) {
            return child;
        }
    }

    return nullptr;
}

std::size_t Scene::object_count() const noexcept {
    return objects_.size();
}

void Scene::update(float delta_time) {
    if (!active_) {
        return;
    }

    for (auto& object : objects_) {
        object->update(delta_time);
    }
}

void Scene::activate() {
    if (active_) {
        return;
    }

    active_ = true;

    if (!initialized_) {
        initialized_ = true;

        for (auto& object : objects_) {
            object->initialize();
        }
    }
}

void Scene::deactivate() noexcept {
    active_ = false;
}

void Scene::clear() noexcept {
    active_ = false;

    for (auto& object : objects_) {
        object->destroy();
    }

    objects_.clear();
    initialized_ = false;
}

} // namespace sao
