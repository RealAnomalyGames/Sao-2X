#pragma once

#include "sao/scene/component.hpp"

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace sao {

class GameObject;

class NativeScript {
public:
    virtual ~NativeScript() = default;

    virtual void on_start(GameObject& object) {
        (void)object;
    }

    virtual void on_update(GameObject& object, float delta_time) {
        (void)object;
        (void)delta_time;
    }

    virtual void on_destroy(GameObject& object) {
        (void)object;
    }
};

class NativeScriptRegistry {
public:
    using Factory = std::function<std::unique_ptr<NativeScript>()>;

    bool register_script(const std::string& name, Factory factory);

    std::unique_ptr<NativeScript> create(
        const std::string& name
    ) const;

    bool contains(const std::string& name) const;
    void clear();

private:
    std::unordered_map<std::string, Factory> factories_;
};

class NativeScriptComponent : public Component {
public:
    NativeScriptComponent(
        NativeScriptRegistry& registry,
        std::string script_name
    );

    const std::string& script_name() const noexcept;
    bool is_loaded() const noexcept;

protected:
    void on_initialize() override;
    void on_update(float delta_time) override;
    void on_destroy() override;

private:
    NativeScriptRegistry* registry_ = nullptr;
    std::string script_name_;
    std::unique_ptr<NativeScript> script_;
};

} // namespace sao
