#pragma once

#include "sao/scene/scene.hpp"

#include <memory>
#include <string>
#include <unordered_map>

namespace sao {

class SceneManager {
public:
    SceneManager() = default;
    ~SceneManager();

    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    Scene& create_scene(const std::string& name);

    bool remove_scene(const std::string& name);

    bool set_active_scene(const std::string& name);

    Scene* active_scene() noexcept;
    const Scene* active_scene() const noexcept;

    Scene* get_scene(const std::string& name) noexcept;
    const Scene* get_scene(const std::string& name) const noexcept;

    bool has_scene(const std::string& name) const noexcept;

    std::size_t scene_count() const noexcept;

    void update(float delta_time);

    void clear() noexcept;

private:
    std::unordered_map<std::string, std::unique_ptr<Scene>> scenes_;
    std::string active_scene_name_;
};

} // namespace sao
