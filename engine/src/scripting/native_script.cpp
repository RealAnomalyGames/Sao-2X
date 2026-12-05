#include "sao/scripting/native_script.hpp"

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

} // namespace sao
