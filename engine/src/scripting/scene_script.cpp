#include "sao/scripting/scene_script.hpp"
#include "sao/scripting/script_runtime.hpp"

#include "sao/scene/scene.hpp"

#include <utility>

namespace sao {

SceneScript::SceneScript(
    ScriptRuntime& runtime,
    Scene& scene,
    std::string script_path
)
    : runtime_(&runtime),
      scene_(&scene),
      script_path_(std::move(script_path)) {
}

SceneScript::~SceneScript() {
    shutdown();
}

bool SceneScript::initialize() {
    if (loaded_) {
        return true;
    }

    if (!runtime_ || !scene_) {
        return false;
    }

    if (!runtime_->is_initialized() && !runtime_->initialize()) {
        return false;
    }

    loaded_ = runtime_->create_instance(
        script_path_,
        nullptr,
        scene_,
        instance_reference_
    );

    if (!loaded_) {
        return false;
    }

    runtime_->call_function(
        instance_reference_,
        "start",
        0.0f,
        nullptr,
        scene_
    );

    return true;
}

void SceneScript::update(float delta_time) {
    if (!loaded_ || !runtime_ || !scene_) {
        return;
    }

    runtime_->call_function(
        instance_reference_,
        "update",
        delta_time,
        nullptr,
        scene_
    );
}

void SceneScript::shutdown() {
    if (runtime_ && loaded_) {
        runtime_->call_function(
            instance_reference_,
            "on_destroy",
            0.0f,
            nullptr,
            scene_
        );

        runtime_->destroy_instance(instance_reference_);
    }

    loaded_ = false;
    instance_reference_ = -2;
}

bool SceneScript::is_loaded() const noexcept {
    return loaded_;
}

const std::string& SceneScript::script_path() const noexcept {
    return script_path_;
}

} // namespace sao
