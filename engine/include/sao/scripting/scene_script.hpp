#pragma once

#include <string>

namespace sao {

class ScriptRuntime;
class Scene;

class SceneScript {
public:
    SceneScript(
        ScriptRuntime& runtime,
        Scene& scene,
        std::string script_path
    );

    ~SceneScript();

    SceneScript(const SceneScript&) = delete;
    SceneScript& operator=(const SceneScript&) = delete;

    bool initialize();
    void update(float delta_time);
    void shutdown();

    bool is_loaded() const noexcept;
    const std::string& script_path() const noexcept;

private:
    ScriptRuntime* runtime_ = nullptr;
    Scene* scene_ = nullptr;
    std::string script_path_;

    int instance_reference_ = -2;
    bool loaded_ = false;
};

} // namespace sao
