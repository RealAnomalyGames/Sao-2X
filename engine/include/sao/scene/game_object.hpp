#pragma once

#include "sao/scene/component.hpp"
#include "sao/scene/transform.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace sao {

class Scene;

class GameObject {
public:
    explicit GameObject(std::string name = "GameObject");
    ~GameObject();

    GameObject(const GameObject&) = delete;
    GameObject& operator=(const GameObject&) = delete;

    std::uint64_t id() const noexcept;
    const std::string& name() const noexcept;
    void set_name(std::string name);

    bool is_active() const noexcept;
    void set_active(bool active) noexcept;

    Transform& transform() noexcept;
    const Transform& transform() const noexcept;

    Transform world_transform() const;

    GameObject* parent() noexcept;
    const GameObject* parent() const noexcept;

    GameObject& add_child(std::unique_ptr<GameObject> child);

    template<typename T, typename... Args>
    T& add_component(Args&&... args) {
        static_assert(
            std::is_base_of<Component, T>::value,
            "T must inherit from sao::Component."
        );

        auto component = std::make_unique<T>(
            std::forward<Args>(args)...
        );

        T& result = *component;
        result.attach(this);

        if (initialized_) {
            result.initialize();
        }

        components_.push_back(std::move(component));
        return result;
    }

    template<typename T>
    T* get_component() noexcept {
        for (auto& component : components_) {
            if (auto* result = dynamic_cast<T*>(component.get())) {
                return result;
            }
        }

        return nullptr;
    }

    template<typename T>
    const T* get_component() const noexcept {
        for (const auto& component : components_) {
            if (auto* result = dynamic_cast<const T*>(component.get())) {
                return result;
            }
        }

        return nullptr;
    }

    template<typename T>
    bool remove_component() {
        for (auto it = components_.begin();
             it != components_.end(); ++it) {

            if (dynamic_cast<T*>(it->get())) {
                (*it)->destroy();
                components_.erase(it);
                return true;
            }
        }

        return false;
    }

    std::size_t component_count() const noexcept;
    std::size_t child_count() const noexcept;

    GameObject* find_child(std::uint64_t id) noexcept;
    const GameObject* find_child(std::uint64_t id) const noexcept;

    bool destroy_child(std::uint64_t id);

private:
    friend class Scene;

    void initialize();
    void update(float delta_time);
    void destroy() noexcept;

    static std::uint64_t next_id() noexcept;

    std::uint64_t id_;
    std::string name_;

    bool active_ = true;
    bool initialized_ = false;
    bool destroyed_ = false;

    Transform transform_;

    GameObject* parent_ = nullptr;

    std::vector<std::unique_ptr<Component>> components_;
    std::vector<std::unique_ptr<GameObject>> children_;
};

} // namespace sao
