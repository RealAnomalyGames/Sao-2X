#include "sao/scene/component.hpp"
#include "sao/scene/game_object.hpp"

namespace sao {

GameObject& Component::owner() noexcept {
    return *owner_;
}

const GameObject& Component::owner() const noexcept {
    return *owner_;
}

bool Component::is_initialized() const noexcept {
    return initialized_;
}

void Component::attach(GameObject* owner) {
    owner_ = owner;
}

void Component::initialize() {
    if (initialized_ || destroyed_) {
        return;
    }

    on_initialize();
    initialized_ = true;
}

void Component::update(float delta_time) {
    if (initialized_ && !destroyed_) {
        on_update(delta_time);
    }
}

void Component::destroy() noexcept {
    if (destroyed_) {
        return;
    }

    if (initialized_) {
        try {
            on_destroy();
        }
        catch (...) {
            // Destruction must not propagate exceptions.
        }
    }

    initialized_ = false;
    destroyed_ = true;
}

} // namespace sao
