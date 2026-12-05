#pragma once

#include "sao/scene/component.hpp"
#include <string>

namespace sao {

class ScriptRuntime;

class ScriptComponent : public Component {
public:
    ScriptComponent(
        ScriptRuntime& runtime,
        std::string script_path
    );

    ~ScriptComponent() override = default;

    const std::string& script_path() const noexcept;
    bool is_loaded() const noexcept;

protected:
    void on_initialize() override;
    void on_update(float delta_time) override;
    void on_destroy() override;

private:
    ScriptRuntime* runtime_ = nullptr;
    std::string script_path_;

    int instance_reference_ = -2;

    bool loaded_ = false;
    bool started_ = false;
};

} // namespace sao
