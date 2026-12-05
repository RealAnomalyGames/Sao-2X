#include "sao/scripting/native_script.hpp"
#include "sao/scene/game_object.hpp"

#include <utility>

namespace sao {

bool NativeScriptRegistry::register_script(
    const std::string& name,
    Factory factory
) {
    if (name.empty() || !factory) {
        return false;
    }

    return factories_.emplace(name, std::move(factory)).second;
}

std::unique_ptr<NativeScript> NativeScriptRegistry::create(
    const std::string& name
) const {
    const auto it = factories_.find(name);

    if (it == factories_.end()) {
        return nullptr;
    }

    return it->second();
}

bool NativeScriptRegistry::contains(const std::string& name) const {
    return factories_.find(name) != factories_.end();
}

void NativeScriptRegistry::clear() {
    factories_.clear();
}

NativeScriptComponent::NativeScriptComponent(
    NativeScriptRegistry& registry,
    std::string script_name
)
    : registry_(&registry),
      script_name_(std::move(script_name)) {
}

const std::string& NativeScriptComponent::script_name() const noexcept {
    return script_name_;
}

bool NativeScriptComponent::is_loaded() const noexcept {
    return script_ != nullptr;
}

void NativeScriptComponent::on_initialize() {
    if (!registry_) {
        return;
    }

    script_ = registry_->create(script_name_);

    if (script_) {
        script_->on_start(owner());
    }
}

void NativeScriptComponent::on_update(float delta_time) {
    if (script_) {
        script_->on_update(owner(), delta_time);
    }
}

void NativeScriptComponent::on_destroy() {
    if (script_) {
        script_->on_destroy(owner());
        script_.reset();
    }
}

} // namespace sao
