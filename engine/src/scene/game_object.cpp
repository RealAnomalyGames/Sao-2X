#include "sao/scene/game_object.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <utility>
#include <stdexcept>

namespace sao {

namespace {

std::atomic<std::uint64_t> object_id_counter{1};

constexpr float degrees_to_radians(float degrees) {
    return degrees * 0.01745329251994329577f;
}

Vector3 rotate_vector(Vector3 value, Vector3 rotation) {
    const float x = degrees_to_radians(rotation.x);
    const float y = degrees_to_radians(rotation.y);
    const float z = degrees_to_radians(rotation.z);

    const float cx = std::cos(x);
    const float sx = std::sin(x);
    const float cy = std::cos(y);
    const float sy = std::sin(y);
    const float cz = std::cos(z);
    const float sz = std::sin(z);

    // X rotation
    Vector3 result{
        value.x,
        value.y * cx - value.z * sx,
        value.y * sx + value.z * cx
    };

    // Y rotation
    result = {
        result.x * cy + result.z * sy,
        result.y,
        -result.x * sy + result.z * cy
    };

    // Z rotation
    result = {
        result.x * cz - result.y * sz,
        result.x * sz + result.y * cz,
        result.z
    };

    return result;
}

} // namespace

std::uint64_t GameObject::next_id() noexcept {
    return object_id_counter.fetch_add(1);
}

GameObject::GameObject(std::string name)
    : id_(next_id()),
      name_(std::move(name)) {
}

GameObject::~GameObject() {
    destroy();
}

std::uint64_t GameObject::id() const noexcept {
    return id_;
}

const std::string& GameObject::name() const noexcept {
    return name_;
}

void GameObject::set_name(std::string name) {
    name_ = std::move(name);
}

bool GameObject::is_active() const noexcept {
    return active_;
}

void GameObject::set_active(bool active) noexcept {
    active_ = active;
}

Transform& GameObject::transform() noexcept {
    return transform_;
}

const Transform& GameObject::transform() const noexcept {
    return transform_;
}

Transform GameObject::world_transform() const {
    if (!parent_) {
        return transform_;
    }

    const Transform parent_transform = parent_->world_transform();

    Vector3 scaled_position{
        transform_.position.x * parent_transform.scale.x,
        transform_.position.y * parent_transform.scale.y,
        transform_.position.z * parent_transform.scale.z
    };

    const Vector3 rotated_position =
        rotate_vector(scaled_position, parent_transform.rotation);

    Transform result;

    result.position = {
        parent_transform.position.x + rotated_position.x,
        parent_transform.position.y + rotated_position.y,
        parent_transform.position.z + rotated_position.z
    };

    result.rotation = {
        parent_transform.rotation.x + transform_.rotation.x,
        parent_transform.rotation.y + transform_.rotation.y,
        parent_transform.rotation.z + transform_.rotation.z
    };

    result.scale = {
        parent_transform.scale.x * transform_.scale.x,
        parent_transform.scale.y * transform_.scale.y,
        parent_transform.scale.z * transform_.scale.z
    };

    return result;
}

GameObject* GameObject::parent() noexcept {
    return parent_;
}

const GameObject* GameObject::parent() const noexcept {
    return parent_;
}

GameObject& GameObject::add_child(
    std::unique_ptr<GameObject> child
) {
    if (!child || child.get() == this || child->parent_) {
        throw std::invalid_argument(
            "Invalid child GameObject."
        );
    }

    child->parent_ = this;

    if (initialized_) {
        child->initialize();
    }

    GameObject& result = *child;
    children_.push_back(std::move(child));

    return result;
}

std::size_t GameObject::component_count() const noexcept {
    return components_.size();
}

std::size_t GameObject::child_count() const noexcept {
    return children_.size();
}

GameObject* GameObject::find_child(std::uint64_t id) noexcept {
    for (auto& child : children_) {
        if (child->id() == id) {
            return child.get();
        }

        if (auto* result = child->find_child(id)) {
            return result;
        }
    }

    return nullptr;
}

const GameObject* GameObject::find_child(
    std::uint64_t id
) const noexcept {
    for (const auto& child : children_) {
        if (child->id() == id) {
            return child.get();
        }

        if (const auto* result = child->find_child(id)) {
            return result;
        }
    }

    return nullptr;
}

void GameObject::initialize() {
    if (initialized_ || destroyed_) {
        return;
    }

    initialized_ = true;

    for (auto& component : components_) {
        component->initialize();
    }

    for (auto& child : children_) {
        child->initialize();
    }
}

void GameObject::update(float delta_time) {
    if (!active_ || destroyed_) {
        return;
    }

    for (auto& component : components_) {
        component->update(delta_time);
    }

    for (auto& child : children_) {
        child->update(delta_time);
    }
}

void GameObject::destroy() noexcept {
    if (destroyed_) {
        return;
    }

    destroyed_ = true;

    for (auto& child : children_) {
        child->destroy();
    }

    children_.clear();

    for (auto& component : components_) {
        component->destroy();
    }

    components_.clear();
}

bool GameObject::destroy_child(std::uint64_t id) {
    for (auto it = children_.begin(); it != children_.end(); ++it) {
        if ((*it)->id() == id) {
            (*it)->destroy();
            children_.erase(it);
            return true;
        }

        if ((*it)->destroy_child(id)) {
            return true;
        }
    }

    return false;
}

} // namespace sao
