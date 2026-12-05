#include "sao/scripting/script_component.hpp"
#include "sao/scripting/script_runtime.hpp"

#include "sao/scene/game_object.hpp"

namespace sao {

ScriptComponent::ScriptComponent(
    ScriptRuntime& runtime,
    std::string script_path
)
    : runtime_(&runtime),
      script_path_(std::move(script_path)) {
}

const std::string& ScriptComponent::script_path() const noexcept {
    return script_path_;
}

bool ScriptComponent::is_loaded() const noexcept {
    return loaded_;
}

void ScriptComponent::on_initialize() {
    if (!runtime_ || !runtime_->is_initialized()) {
        if (runtime_) {
            runtime_->initialize();
        }
    }

    if (!runtime_) {
        return;
    }

    loaded_ = runtime_->create_instance(
        script_path_,
        &owner(),
        nullptr,
        instance_reference_
    );

    if (loaded_) {
        started_ = runtime_->call_function(
            instance_reference_,
            "start",
            0.0f,
            &owner(),
            nullptr
        );
    }
}

void ScriptComponent::on_update(float delta_time) {
    if (!loaded_ || !runtime_) {
        return;
    }

    runtime_->call_function(
        instance_reference_,
        "update",
        delta_time,
        &owner(),
        nullptr
    );
}

void ScriptComponent::on_destroy() {
    if (runtime_ && loaded_) {
        runtime_->call_function(
            instance_reference_,
            "on_destroy",
            0.0f,
            &owner(),
            nullptr
        );

        runtime_->destroy_instance(instance_reference_);
    }

    loaded_ = false;
}

} // namespace sao
