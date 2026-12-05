#pragma once

#include "sao/scene/transform.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace sao {

class Scene;
class GameObject;
class ScriptRuntime;

struct Prefab {
    std::string name;
    Transform transform{};
    bool active = true;

    std::vector<std::string> scripts;
};

class PrefabManager {
public:
    explicit PrefabManager(ScriptRuntime* runtime = nullptr);

    void set_script_runtime(ScriptRuntime* runtime) noexcept;

    bool register_prefab(const Prefab& prefab);
    bool remove_prefab(const std::string& name);

    const Prefab* find(const std::string& name) const noexcept;

    GameObject* instantiate(
        Scene& scene,
        const std::string& name
    );

    bool save_file(
        const std::string& path,
        const std::string& name
    ) const;

    bool load_file(const std::string& path);

    std::size_t prefab_count() const noexcept;
    void clear();

private:
    ScriptRuntime* runtime_ = nullptr;

    std::unordered_map<std::string, Prefab> prefabs_;
};

} // namespace sao
