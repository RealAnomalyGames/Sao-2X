#include "sao/scripting/script_runtime.hpp"

#include "sao/animation/animation.hpp"
#include "sao/physics/physics_body.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/scene/scene.hpp"
#include "sao/scripting/prefab.hpp"

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

#include <cstdint>
#include <memory>

namespace sao {

namespace {

void push_vector(lua_State* state, const Vector3& value) {
    lua_createtable(state, 0, 3);

    lua_pushnumber(state, value.x);
    lua_setfield(state, -2, "x");

    lua_pushnumber(state, value.y);
    lua_setfield(state, -2, "y");

    lua_pushnumber(state, value.z);
    lua_setfield(state, -2, "z");
}

Vector3 read_vector(lua_State* state, int index) {
    Vector3 value{};

    lua_getfield(state, index, "x");
    value.x = static_cast<float>(luaL_optnumber(state, -1, 0));
    lua_pop(state, 1);

    lua_getfield(state, index, "y");
    value.y = static_cast<float>(luaL_optnumber(state, -1, 0));
    lua_pop(state, 1);

    lua_getfield(state, index, "z");
    value.z = static_cast<float>(luaL_optnumber(state, -1, 0));
    lua_pop(state, 1);

    return value;
}

void register_function(
    lua_State* state,
    const char* table_name,
    const char* function_name,
    lua_CFunction function
) {
    lua_getglobal(state, table_name);

    if (!lua_istable(state, -1)) {
        lua_pop(state, 1);
        lua_newtable(state);
        lua_pushvalue(state, -1);
        lua_setglobal(state, table_name);
    }

    lua_pushcfunction(state, function);
    lua_setfield(state, -2, function_name);
    lua_pop(state, 1);
}

} // namespace

ScriptRuntime::ScriptRuntime() = default;

ScriptRuntime::~ScriptRuntime() {
    shutdown();
}

bool ScriptRuntime::initialize() {
    if (state_) {
        return true;
    }

    state_ = luaL_newstate();

    if (!state_) {
        last_error_ = "Failed to create Lua state.";
        return false;
    }

    luaL_openlibs(state_);

    lua_pushlightuserdata(state_, this);
    lua_setfield(state_, LUA_REGISTRYINDEX, "sao_runtime");

    register_api();

    last_error_.clear();
    return true;
}

void ScriptRuntime::shutdown() {
    if (state_) {
        lua_close(state_);
        state_ = nullptr;
    }

    current_object_ = nullptr;
    current_scene_ = nullptr;
    current_delta_ = 0.0f;
}

bool ScriptRuntime::is_initialized() const noexcept {
    return state_ != nullptr;
}

void ScriptRuntime::set_input_manager(InputManager* manager) noexcept {
    input_ = manager;
}

void ScriptRuntime::set_scene_manager(SceneManager* manager) noexcept {
    scenes_ = manager;
}

void ScriptRuntime::set_audio_manager(AudioManager* manager) noexcept {
    audio_ = manager;
}

void ScriptRuntime::set_physics_manager(PhysicsManager* manager) noexcept {
    physics_ = manager;
}

void ScriptRuntime::set_asset_pipeline(AssetPipeline* pipeline) noexcept {
    assets_ = pipeline;
}

void ScriptRuntime::set_ui_manager(UIManager* manager) noexcept {
    ui_ = manager;
}

void ScriptRuntime::set_prefab_manager(PrefabManager* manager) noexcept {
    prefabs_ = manager;
}

ScriptRuntime* ScriptRuntime::from_state(lua_State* state) {
    lua_getfield(state, LUA_REGISTRYINDEX, "sao_runtime");

    auto* runtime = static_cast<ScriptRuntime*>(
        lua_touserdata(state, -1)
    );

    lua_pop(state, 1);
    return runtime;
}

void ScriptRuntime::register_api() {
    lua_newtable(state_);
    lua_setglobal(state_, "Object");

    register_function(state_, "Object", "get_name", object_get_name);
    register_function(state_, "Object", "set_name", object_set_name);
    register_function(state_, "Object", "get_position", object_get_position);
    register_function(state_, "Object", "set_position", object_set_position);
    register_function(state_, "Object", "get_rotation", object_get_rotation);
    register_function(state_, "Object", "set_rotation", object_set_rotation);
    register_function(state_, "Object", "get_scale", object_get_scale);
    register_function(state_, "Object", "set_scale", object_set_scale);
    register_function(state_, "Object", "is_active", object_is_active);
    register_function(state_, "Object", "set_active", object_set_active);

    lua_newtable(state_);
    lua_setglobal(state_, "Input");

    register_function(state_, "Input", "is_key_down", input_key_down);
    register_function(state_, "Input", "is_key_pressed", input_key_pressed);
    register_function(state_, "Input", "is_key_released", input_key_released);

    lua_newtable(state_);
    lua_setglobal(state_, "Audio");

    register_function(state_, "Audio", "play", audio_play);
    register_function(state_, "Audio", "play_music", audio_play_music);
    register_function(state_, "Audio", "stop_music", audio_stop_music);
    register_function(state_, "Audio", "pause_music", audio_pause_music);
    register_function(state_, "Audio", "resume_music", audio_resume_music);

    lua_newtable(state_);
    lua_setglobal(state_, "Scene");

    register_function(state_, "Scene", "load", scene_load);
    register_function(state_, "Scene", "create_object", scene_create_object);
    register_function(state_, "Scene", "destroy_object", scene_destroy_object);
    register_function(state_, "Scene", "instantiate", scene_instantiate);

    lua_newtable(state_);
    lua_setglobal(state_, "Physics");

    register_function(state_, "Physics", "apply_force", physics_apply_force);
    register_function(state_, "Physics", "apply_impulse", physics_apply_impulse);
    register_function(state_, "Physics", "set_velocity", physics_set_velocity);
    register_function(state_, "Physics", "get_velocity", physics_get_velocity);

    lua_newtable(state_);
    lua_setglobal(state_, "Animation");

    register_function(state_, "Animation", "is_playing", animation_is_playing);

    lua_newtable(state_);
    lua_setglobal(state_, "UI");

    register_function(state_, "UI", "create_label", ui_create_label);
    register_function(state_, "UI", "create_button", ui_create_button);
    register_function(state_, "UI", "set_text", ui_set_text);
    register_function(state_, "UI", "set_position", ui_set_position);

    lua_newtable(state_);
    lua_setglobal(state_, "Time");

    register_function(state_, "Time", "delta", time_delta);

    lua_newtable(state_);
    lua_setglobal(state_, "Assets");

    register_function(state_, "Assets", "load_audio", assets_load_audio);
}

void ScriptRuntime::set_context(
    GameObject* object,
    Scene* scene,
    float delta_time
) {
    current_object_ = object;
    current_scene_ = scene;
    current_delta_ = delta_time;
}

bool ScriptRuntime::execute_string(
    const std::string& source,
    GameObject* object,
    Scene* scene,
    float delta_time
) {
    if (!state_ && !initialize()) {
        return false;
    }

    set_context(object, scene, delta_time);

    if (luaL_loadstring(state_, source.c_str()) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    if (lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    last_error_.clear();
    return true;
}

bool ScriptRuntime::execute_file(
    const std::string& path,
    GameObject* object,
    Scene* scene,
    float delta_time
) {
    if (!state_ && !initialize()) {
        return false;
    }

    set_context(object, scene, delta_time);

    if (luaL_loadfile(state_, path.c_str()) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    if (lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    last_error_.clear();
    return true;
}

bool ScriptRuntime::create_instance(
    const std::string& path,
    GameObject* object,
    Scene* scene,
    int& instance_reference
) {
    if (!state_ && !initialize()) {
        return false;
    }

    set_context(object, scene, 0.0f);

    if (luaL_loadfile(state_, path.c_str()) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    // Stack: [chunk]
    lua_newtable(state_);

    // Give this script a private environment with standard Lua globals
    // available through its metatable.
    lua_newtable(state_);
    lua_pushglobaltable(state_);
    lua_setfield(state_, -2, "__index");
    lua_setmetatable(state_, -2);

    // Stack: [chunk, environment]
    lua_pushvalue(state_, -1);

    // Retain the environment before assigning it to the chunk.
    const int environment_reference =
        luaL_ref(state_, LUA_REGISTRYINDEX);

    // Set the chunk's _ENV to this script's private environment.
    if (!lua_setupvalue(state_, -2, 1)) {
        luaL_unref(state_, LUA_REGISTRYINDEX, environment_reference);
        lua_pop(state_, 1);
        last_error_ = "Lua chunk has no _ENV upvalue.";
        return false;
    }

    // Stack: [chunk]
    if (lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        luaL_unref(state_, LUA_REGISTRYINDEX, environment_reference);
        return false;
    }

    instance_reference = environment_reference;
    last_error_.clear();
    return true;
}

bool ScriptRuntime::call_function(
    int instance_reference,
    const std::string& function,
    float delta_time,
    GameObject* object,
    Scene* scene
) {
    if (!state_ || instance_reference == LUA_NOREF) {
        return false;
    }

    set_context(object, scene, delta_time);

    // Resolve callbacks in the same private environment that executed
    // the script's top-level code.
    lua_rawgeti(state_, LUA_REGISTRYINDEX, instance_reference);
    lua_getfield(state_, -1, function.c_str());
    lua_remove(state_, -2);

    // Lifecycle callbacks are optional.
    if (!lua_isfunction(state_, -1)) {
        lua_pop(state_, 1);
        return true;
    }

    lua_pushnumber(state_, delta_time);

    if (lua_pcall(state_, 1, 0, 0) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    last_error_.clear();
    return true;
}

void ScriptRuntime::destroy_instance(int instance_reference) {
    if (state_ && instance_reference != LUA_NOREF) {
        luaL_unref(state_, LUA_REGISTRYINDEX, instance_reference);
    }
}

// Object API

int ScriptRuntime::object_get_name(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    lua_pushstring(state, runtime->current_object_->name().c_str());
    return 1;
}

int ScriptRuntime::object_set_name(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->set_name(luaL_checkstring(state, 1));
    }

    return 0;
}

int ScriptRuntime::object_get_position(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    push_vector(state, runtime->current_object_->transform().position);
    return 1;
}

int ScriptRuntime::object_set_position(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->transform().position = read_vector(state, 1);
    }

    return 0;
}

int ScriptRuntime::object_get_rotation(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    push_vector(state, runtime->current_object_->transform().rotation);
    return 1;
}

int ScriptRuntime::object_set_rotation(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->transform().rotation = read_vector(state, 1);
    }

    return 0;
}

int ScriptRuntime::object_get_scale(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    push_vector(state, runtime->current_object_->transform().scale);
    return 1;
}

int ScriptRuntime::object_set_scale(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->transform().scale = read_vector(state, 1);
    }

    return 0;
}

int ScriptRuntime::object_is_active(lua_State* state) {
    auto* runtime = from_state(state);

    lua_pushboolean(
        state,
        runtime && runtime->current_object_ &&
        runtime->current_object_->is_active()
    );

    return 1;
}

int ScriptRuntime::object_set_active(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->set_active(
            lua_toboolean(state, 1) != 0
        );
    }

    return 0;
}

// Input API: key values are the numeric KeyCode values from input_types.hpp.

int ScriptRuntime::input_key_down(lua_State* state) {
    auto* runtime = from_state(state);

    const auto key = static_cast<KeyCode>(luaL_checkinteger(state, 1));

    lua_pushboolean(
        state,
        runtime && runtime->input_ && runtime->input_->key_down(key)
    );

    return 1;
}

int ScriptRuntime::input_key_pressed(lua_State* state) {
    auto* runtime = from_state(state);

    const auto key = static_cast<KeyCode>(luaL_checkinteger(state, 1));

    lua_pushboolean(
        state,
        runtime && runtime->input_ && runtime->input_->key_pressed(key)
    );

    return 1;
}

int ScriptRuntime::input_key_released(lua_State* state) {
    auto* runtime = from_state(state);

    const auto key = static_cast<KeyCode>(luaL_checkinteger(state, 1));

    lua_pushboolean(
        state,
        runtime && runtime->input_ && runtime->input_->key_released(key)
    );

    return 1;
}

// Audio API

int ScriptRuntime::audio_play(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        auto clip = runtime->audio_->load(luaL_checkstring(state, 1));

        if (clip) {
            runtime->audio_->play(clip);
        }
    }

    return 0;
}

int ScriptRuntime::audio_play_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        auto clip = runtime->audio_->load(luaL_checkstring(state, 1));
        const bool looping = lua_toboolean(state, 2) != 0;

        if (clip) {
            runtime->audio_->play_music(clip, looping);
        }
    }

    return 0;
}

int ScriptRuntime::audio_stop_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        runtime->audio_->stop_music();
    }

    return 0;
}

int ScriptRuntime::audio_pause_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        runtime->audio_->pause_music();
    }

    return 0;
}

int ScriptRuntime::audio_resume_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        runtime->audio_->resume_music();
    }

    return 0;
}

// Scene API

int ScriptRuntime::scene_load(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->scenes_) {
        runtime->scenes_->set_active_scene(luaL_checkstring(state, 1));
    }

    return 0;
}

int ScriptRuntime::scene_create_object(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_scene_) {
        lua_pushnil(state);
        return 1;
    }

    const char* name = luaL_optstring(state, 1, "GameObject");
    GameObject& object = runtime->current_scene_->create_object(name);

    lua_pushinteger(state, static_cast<lua_Integer>(object.id()));
    return 1;
}

int ScriptRuntime::scene_destroy_object(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_scene_) {
        lua_pushboolean(state, false);
        return 1;
    }

    const auto id = static_cast<std::uint64_t>(
        luaL_checkinteger(state, 1)
    );

    lua_pushboolean(
        state,
        runtime->current_scene_->destroy_object(id)
    );

    return 1;
}

int ScriptRuntime::scene_instantiate(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->prefabs_ || !runtime->current_scene_) {
        lua_pushnil(state);
        return 1;
    }

    GameObject* object = runtime->prefabs_->instantiate(
        *runtime->current_scene_,
        luaL_checkstring(state, 1)
    );

    if (!object) {
        lua_pushnil(state);
        return 1;
    }

    lua_pushinteger(state, static_cast<lua_Integer>(object->id()));
    return 1;
}

// Physics API operates on the PhysicsBody attached to the current object.

int ScriptRuntime::physics_apply_force(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        auto* body =
            runtime->current_object_->get_component<PhysicsBody>();

        if (body) {
            body->apply_force(read_vector(state, 1));
        }
    }

    return 0;
}

int ScriptRuntime::physics_apply_impulse(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        auto* body =
            runtime->current_object_->get_component<PhysicsBody>();

        if (body) {
            body->apply_impulse(read_vector(state, 1));
        }
    }

    return 0;
}

int ScriptRuntime::physics_set_velocity(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        auto* body =
            runtime->current_object_->get_component<PhysicsBody>();

        if (body) {
            body->set_velocity(read_vector(state, 1));
        }
    }

    return 0;
}

int ScriptRuntime::physics_get_velocity(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    auto* body =
        runtime->current_object_->get_component<PhysicsBody>();

    if (!body) {
        lua_pushnil(state);
        return 1;
    }

    push_vector(state, body->velocity());
    return 1;
}

// Animation API

int ScriptRuntime::animation_is_playing(lua_State* state) {
    auto* runtime = from_state(state);

    bool playing = false;

    if (runtime && runtime->current_object_) {
        auto* player =
            runtime->current_object_->get_component<AnimationPlayer>();

        playing = player && player->is_playing();
    }

    lua_pushboolean(state, playing);
    return 1;
}

// UI API

int ScriptRuntime::ui_create_label(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->ui_) {
        lua_pushnil(state);
        return 1;
    }

    auto& label = runtime->ui_->add<UILabel>(
        luaL_optstring(state, 1, "")
    );

    label.set_position(
        static_cast<float>(luaL_optnumber(state, 2, 0)),
        static_cast<float>(luaL_optnumber(state, 3, 0))
    );

    // UI elements are referenced by their address for the lifetime
    // of the UI tree. Lua receives the address as an integer handle.
    lua_pushinteger(
        state,
        static_cast<lua_Integer>(
            reinterpret_cast<std::uintptr_t>(&label)
        )
    );

    return 1;
}

int ScriptRuntime::ui_create_button(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->ui_) {
        lua_pushnil(state);
        return 1;
    }

    auto& button = runtime->ui_->add<UIButton>(
        luaL_optstring(state, 1, "")
    );

    button.set_position(
        static_cast<float>(luaL_optnumber(state, 2, 0)),
        static_cast<float>(luaL_optnumber(state, 3, 0))
    );

    lua_pushinteger(
        state,
        static_cast<lua_Integer>(
            reinterpret_cast<std::uintptr_t>(&button)
        )
    );

    return 1;
}

int ScriptRuntime::ui_set_text(lua_State* state) {
    const auto handle = static_cast<std::uintptr_t>(
        luaL_checkinteger(state, 1)
    );

    auto* element = reinterpret_cast<UIElement*>(handle);
    const std::string text = luaL_checkstring(state, 2);

    if (auto* label = dynamic_cast<UILabel*>(element)) {
        label->set_text(text);
    } else if (auto* button = dynamic_cast<UIButton*>(element)) {
        button->set_text(text);
    }

    return 0;
}

int ScriptRuntime::ui_set_position(lua_State* state) {
    const auto handle = static_cast<std::uintptr_t>(
        luaL_checkinteger(state, 1)
    );

    auto* element = reinterpret_cast<UIElement*>(handle);

    if (element) {
        element->set_position(
            static_cast<float>(luaL_checknumber(state, 2)),
            static_cast<float>(luaL_checknumber(state, 3))
        );
    }

    return 0;
}

// Time and asset API

int ScriptRuntime::time_delta(lua_State* state) {
    auto* runtime = from_state(state);

    lua_pushnumber(
        state,
        runtime ? runtime->current_delta_ : 0.0
    );

    return 1;
}

int ScriptRuntime::assets_load_audio(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->assets_) {
        lua_pushboolean(state, false);
        return 1;
    }

    auto clip = runtime->assets_->load_audio(
        luaL_checkstring(state, 1)
    );

    lua_pushboolean(state, clip != nullptr);
    return 1;
}

const std::string& ScriptRuntime::last_error() const noexcept {
    return last_error_;
}

void ScriptRuntime::clear_error() {
    last_error_.clear();
}

} // namespace sao
