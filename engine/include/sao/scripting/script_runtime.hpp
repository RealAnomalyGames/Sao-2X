#pragma once

#include "sao/scene/scene.hpp"

#include <memory>
#include <string>

struct lua_State;

namespace sao {

class InputManager;
class SceneManager;
class AudioManager;
class PhysicsManager;
class UIManager;
class AssetPipeline;
class GameObject;

class ScriptRuntime {
public:
    ScriptRuntime();
    ~ScriptRuntime();

    ScriptRuntime(const ScriptRuntime&) = delete;
    ScriptRuntime& operator=(const ScriptRuntime&) = delete;

    bool initialize();
    void shutdown();

    bool is_initialized() const noexcept;

    void set_input_manager(InputManager* manager) noexcept;
    void set_scene_manager(SceneManager* manager) noexcept;
    void set_audio_manager(AudioManager* manager) noexcept;
    void set_physics_manager(PhysicsManager* manager) noexcept;
    void set_ui_manager(UIManager* manager) noexcept;
    void set_asset_pipeline(AssetPipeline* pipeline) noexcept;

    bool execute_string(
        const std::string& source,
        const std::string& chunk_name = "script"
    );

    bool execute_file(const std::string& path);

    int create_instance(
        const std::string& source,
        GameObject* object,
        Scene* scene
    );

    bool call_start(int instance);
    bool call_update(int instance, float delta_time);
    bool call_collision(int instance, GameObject* other);
    void destroy_instance(int instance);

    const std::string& last_error() const noexcept;
    void clear_error() noexcept;

    struct Context {
        GameObject* object = nullptr;
        Scene* scene = nullptr;
    };

    static ScriptRuntime* current() noexcept {
        return active_runtime_;
    }

    Context& active_context() noexcept {
        return active_context_;
    }

    InputManager* input_manager() const noexcept { return input_; }
    SceneManager* scene_manager() const noexcept { return scenes_; }
    AudioManager* audio_manager() const noexcept { return audio_; }
    PhysicsManager* physics_manager() const noexcept { return physics_; }
    UIManager* ui_manager() const noexcept { return ui_; }
    AssetPipeline* asset_pipeline() const noexcept { return assets_; }

private:
    friend class ScriptComponent;
    friend class SceneScript;

    struct Context {
        GameObject* object = nullptr;
        Scene* scene = nullptr;
    };

    bool register_api();
    bool run_callback(
        int instance,
        const char* function,
        float delta_time = 0.0f,
        GameObject* other = nullptr
    );

    bool report_lua_error(const std::string& operation);

    void push_engine_api(const Context& context);
    void synchronize_object_from_lua(
        int environment,
        GameObject* object
    );

    static ScriptRuntime* active_runtime_;

    lua_State* state_ = nullptr;

    InputManager* input_ = nullptr;
    SceneManager* scenes_ = nullptr;
    AudioManager* audio_ = nullptr;
    PhysicsManager* physics_ = nullptr;
    UIManager* ui_ = nullptr;
    AssetPipeline* assets_ = nullptr;

    Context active_context_{};

    std::string last_error_;
};

} // namespace sao
