#include "sao/scripting/prefab.hpp"

#include "sao/scripting/script_component.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/scene/scene.hpp"

namespace sao {

PrefabManager::PrefabManager(ScriptRuntime* runtime)
    : runtime_(runtime) {
}

void PrefabManager::set_script_runtime(ScriptRuntime* runtime) noexcept {
    runtime_ = runtime;
}

bool PrefabManager::register_prefab(const Prefab& prefab) {
    if (prefab.name.empty()) {
        return false;
    }

    return prefabs_.emplace(prefab.name, prefab).second;
}

bool PrefabManager::remove_prefab(const std::string& name) {
    return prefabs_.erase(name) > 0;
}

const Prefab* PrefabManager::find(
    const std::string& name
) const noexcept {
    const auto it = prefabs_.find(name);

    if (it == prefabs_.end()) {
        return nullptr;
    }

    return &it->second;
}

GameObject* PrefabManager::instantiate(
    Scene& scene,
    const std::string& name
) {
    const Prefab* prefab = find(name);

    if (!prefab) {
        return nullptr;
    }

    GameObject& object = scene.create_object(prefab->name);

    object.transform() = prefab->transform;
    object.set_active(prefab->active);

    if (runtime_) {
        for (const auto& script : prefab->scripts) {
            object.add_component<ScriptComponent>(
                *runtime_,
                script
            );
        }
    }

    return &object;
}

std::size_t PrefabManager::prefab_count() const noexcept {
    return prefabs_.size();
}

void PrefabManager::clear() {
    prefabs_.clear();
}

} // namespace sao
