#pragma once

#include "sao/scene/game_object.hpp"

#include <functional>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace sao {

class Scene {
public:
    explicit Scene(std::string name);
    ~Scene();

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    const std::string& name() const noexcept;

    bool is_active() const noexcept;

    GameObject& create_object(
        const std::string& name = "GameObject"
    );

    bool destroy_object(std::uint64_t id);

    GameObject* find_object(std::uint64_t id) noexcept;
    const GameObject* find_object(std::uint64_t id) const noexcept;

    std::size_t object_count() const noexcept;

    void update(float delta_time);

    void visit_objects(const std::function<void(GameObject&)>& visitor) const;

private:
    friend class SceneManager;

    void activate();
    void deactivate() noexcept;
    void clear() noexcept;

    std::string name_;
    bool active_ = false;
    bool initialized_ = false;

    std::vector<std::unique_ptr<GameObject>> objects_;
};

} // namespace sao
