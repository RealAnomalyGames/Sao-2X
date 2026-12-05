#include "sao/scripting/prefab.hpp"

#include "sao/scripting/script_component.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/scene/scene.hpp"

#include <fstream>
#include <iomanip>
#include <utility>

namespace sao {

PrefabManager::PrefabManager(ScriptRuntime* runtime)
    : runtime_(runtime) {
}

void PrefabManager::set_script_runtime(
    ScriptRuntime* runtime
) noexcept {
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

    return it == prefabs_.end() ? nullptr : &it->second;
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

bool PrefabManager::save_file(
    const std::string& path,
    const std::string& name
) const {
    const Prefab* prefab = find(name);

    if (!prefab) {
        return false;
    }

    std::ofstream file(path);

    if (!file) {
        return false;
    }

    file << "SAO2X_PREFAB 1\n";
    file << std::quoted(prefab->name) << '\n';
    file << prefab->active << '\n';

    file << std::setprecision(9)
         << prefab->transform.position.x << ' '
         << prefab->transform.position.y << ' '
         << prefab->transform.position.z << '\n';

    file << prefab->transform.rotation.x << ' '
         << prefab->transform.rotation.y << ' '
         << prefab->transform.rotation.z << '\n';

    file << prefab->transform.scale.x << ' '
         << prefab->transform.scale.y << ' '
         << prefab->transform.scale.z << '\n';

    file << prefab->scripts.size() << '\n';

    for (const auto& script : prefab->scripts) {
        file << std::quoted(script) << '\n';
    }

    return file.good();
}

bool PrefabManager::load_file(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        return false;
    }

    std::string signature;
    int version = 0;

    if (!(file >> signature >> version)) {
        return false;
    }

    if (signature != "SAO2X_PREFAB" || version != 1) {
        return false;
    }

    Prefab prefab;

    if (!(file >> std::quoted(prefab.name))) {
        return false;
    }

    if (!(file >> prefab.active)) {
        return false;
    }

    if (!(file
        >> prefab.transform.position.x
        >> prefab.transform.position.y
        >> prefab.transform.position.z
        >> prefab.transform.rotation.x
        >> prefab.transform.rotation.y
        >> prefab.transform.rotation.z
        >> prefab.transform.scale.x
        >> prefab.transform.scale.y
        >> prefab.transform.scale.z)) {
        return false;
    }

    std::size_t script_count = 0;

    if (!(file >> script_count) || script_count > 4096) {
        return false;
    }

    prefab.scripts.reserve(script_count);

    for (std::size_t i = 0; i < script_count; ++i) {
        std::string script;

        if (!(file >> std::quoted(script))) {
            return false;
        }

        prefab.scripts.push_back(std::move(script));
    }

    return register_prefab(prefab);
}

std::size_t PrefabManager::prefab_count() const noexcept {
    return prefabs_.size();
}

void PrefabManager::clear() {
    prefabs_.clear();
}

} // namespace sao
