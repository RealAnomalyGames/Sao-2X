#pragma once

#include "sao/audio/audio_manager.hpp"
#include "sao/input/input_manager.hpp"
#include "sao/physics/physics_manager.hpp"
#include "sao/scene/scene_manager.hpp"
#include "sao/assets/asset_pipeline.hpp"
#include "sao/ui/ui.hpp"

#include <string>

struct lua_State;

namespace sao {

class GameObject;
class Scene;
class PrefabManager;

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
    void set_asset_pipeline(AssetPipeline* pipeline) noexcept;
    void set_ui_manager(UIManager* manager) noexcept;
    void set_prefab_manager(PrefabManager* manager) noexcept;

    bool execute_string(
        const std::string& source,
        GameObject* object = nullptr,
        Scene* scene = nullptr,
        float delta_time = 0.0f
    );

    bool execute_file(
        const std::string& path,
        GameObject* object = nullptr,
        Scene* scene = nullptr,
        float delta_time = 0.0f
    );

    bool create_instance(
        const std::string& path,
        GameObject* object,
        Scene* scene,
        int& instance_reference
    );

    bool call_function(
        int instance_reference,
        const std::string& function,
        float delta_time = 0.0f,
        GameObject* object = nullptr,
        Scene* scene = nullptr
    );

    void destroy_instance(int instance_reference);

    const std::string& last_error() const noexcept;
    void clear_error();

private:
    friend class ScriptComponent;
    friend class SceneScript;

    void register_api();
    void set_context(GameObject* object, Scene* scene, float delta_time);

    static ScriptRuntime* from_state(lua_State* state);

    static int object_get_name(lua_State*);
    static int object_set_name(lua_State*);
    static int object_get_position(lua_State*);
    static int object_set_position(lua_State*);
    static int object_get_rotation(lua_State*);
    static int object_set_rotation(lua_State*);
    static int object_get_scale(lua_State*);
    static int object_set_scale(lua_State*);
    static int object_is_active(lua_State*);
    static int object_set_active(lua_State*);

    static int input_key_down(lua_State*);
    static int input_key_pressed(lua_State*);
    static int input_key_released(lua_State*);

    static int audio_play(lua_State*);
    static int audio_play_music(lua_State*);
    static int audio_stop_music(lua_State*);
    static int audio_pause_music(lua_State*);
    static int audio_resume_music(lua_State*);

    static int scene_load(lua_State*);
    static int scene_create_object(lua_State*);
    static int scene_destroy_object(lua_State*);
    static int scene_instantiate(lua_State*);

    static int physics_apply_force(lua_State*);
    static int physics_apply_impulse(lua_State*);
    static int physics_set_velocity(lua_State*);
    static int physics_get_velocity(lua_State*);

    static int animation_is_playing(lua_State*);

    static int ui_create_label(lua_State*);
    static int ui_create_button(lua_State*);
    static int ui_set_text(lua_State*);
    static int ui_set_position(lua_State*);

    static int time_delta(lua_State*);

    static int assets_load_audio(lua_State*);

    lua_State* state_ = nullptr;

    InputManager* input_ = nullptr;
    SceneManager* scenes_ = nullptr;
    AudioManager* audio_ = nullptr;
    PhysicsManager* physics_ = nullptr;
    AssetPipeline* assets_ = nullptr;
    UIManager* ui_ = nullptr;
    PrefabManager* prefabs_ = nullptr;

    GameObject* current_object_ = nullptr;
    Scene* current_scene_ = nullptr;
    float current_delta_ = 0.0f;

    std::string last_error_;
};

} // namespace sao
