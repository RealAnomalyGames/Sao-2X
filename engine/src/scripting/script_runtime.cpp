#include "sao/scripting/script_runtime.hpp"
#include "sao/physics/physics_body.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/scene/scene.hpp"

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#include <algorithm>
#include <filesystem>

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
    Vector3 result{};

    lua_getfield(state, index, "x");
    result.x = static_cast<float>(luaL_optnumber(state, -1, 0.0));
    lua_pop(state, 1);

    lua_getfield(state, index, "y");
    result.y = static_cast<float>(luaL_optnumber(state, -1, 0.0));
    lua_pop(state, 1);

    lua_getfield(state, index, "z");
    result.z = static_cast<float>(luaL_optnumber(state, -1, 0.0));
    lua_pop(state, 1);

    return result;
}

void register_function(
    lua_State* state,
    const char* table,
    const char* name,
    lua_CFunction function
) {
    lua_getglobal(state, table);

    if (!lua_istable(state, -1)) {
        lua_pop(state, 1);
        lua_newtable(state);
        lua_pushvalue(state, -1);
        lua_setglobal(state, table);
    }

    lua_pushcfunction(state, function);
    lua_setfield(state, -2, name);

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
        last_error_ = "Could not create Lua state.";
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
    // Object API
    lua_newtable(state_);
    lua_setglobal(state_, "Object");

    register_function(state_, "Object", "get_name",
                      lua_object_get_name);
    register_function(state_, "Object", "set_name",
                      lua_object_set_name);
    register_function(state_, "Object", "get_position",
                      lua_object_get_position);
    register_function(state_, "Object", "set_position",
                      lua_object_set_position);
    register_function(state_, "Object", "is_active",
                      lua_object_get_active);
    register_function(state_, "Object", "set_active",
                      lua_object_set_active);

    // Input API
    lua_newtable(state_);
    lua_setglobal(state_, "Input");

    register_function(state_, "Input", "is_key_down",
                      lua_input_key_down);
    register_function(state_, "Input", "is_key_pressed",
                      lua_input_key_pressed);
    register_function(state_, "Input", "is_key_released",
                      lua_input_key_released);

    // Audio API
    lua_newtable(state_);
    lua_setglobal(state_, "Audio");

    register_function(state_, "Audio", "play", lua_audio_play);
    register_function(state_, "Audio", "play_music", lua_audio_play_music);
    register_function(state_, "Audio", "stop_music", lua_audio_stop_music);
    register_function(state_, "Audio", "pause_music", lua_audio_pause_music);
    register_function(state_, "Audio", "resume_music", lua_audio_resume_music);

    // Scene API
    lua_newtable(state_);
    lua_setglobal(state_, "Scene");

    register_function(state_, "Scene", "load", lua_scene_load);
    register_function(state_, "Scene", "create_object",
                      lua_scene_create_object);
    register_function(state_, "Scene", "destroy_object",
                      lua_scene_destroy_object);

    // Physics API
    lua_newtable(state_);
    lua_setglobal(state_, "Physics");

    register_function(state_, "Physics", "apply_force",
                      lua_physics_apply_force);
    register_function(state_, "Physics", "apply_impulse",
                      lua_physics_apply_impulse);
    register_function(state_, "Physics", "set_velocity",
                      lua_physics_set_velocity);

    // Time API
    lua_newtable(state_);
    lua_setglobal(state_, "Time");

    register_function(state_, "Time", "delta", lua_time_delta);

    // Asset API
    lua_newtable(state_);
    lua_setglobal(state_, "Assets");

    register_function(state_, "Assets", "load_audio",
                      lua_assets_load_audio);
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

    // Each script receives its own environment table.
    lua_newtable(state_);

    lua_newtable(state_);
    lua_pushglobaltable(state_);
    lua_setfield(state_, -2, "__index");
    lua_setmetatable(state_, -2);

    // Give the script an object table containing its current properties.
    lua_newtable(state_);

    if (object) {
        lua_pushstring(state_, object->name().c_str());
        lua_setfield(state_, -2, "name");

        lua_pushboolean(state_, object->is_active());
        lua_setfield(state_, -2, "active");

        push_vector(state_, object->transform().position);
        lua_setfield(state_, -2, "position");

        push_vector(state_, object->transform().rotation);
        lua_setfield(state_, -2, "rotation");

        push_vector(state_, object->transform().scale);
        lua_setfield(state_, -2, "scale");
    }

    lua_setfield(state_, -2, "Object");

    // Set the script's _ENV upvalue.
    lua_setupvalue(state_, -2, 1);

    if (lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 1);
        return false;
    }

    // Store the environment in the registry.
    // The environment is still on the stack.
    lua_pop(state_, 1);

    // Create a fresh environment for callbacks.
    lua_newtable(state_);
    lua_newtable(state_);
    lua_pushglobaltable(state_);
    lua_setfield(state_, -2, "__index");
    lua_setmetatable(state_, -2);

    instance_reference = luaL_ref(state_, LUA_REGISTRYINDEX);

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

    lua_rawgeti(state_, LUA_REGISTRYINDEX, instance_reference);
    lua_getfield(state_, -1, function.c_str());

    if (!lua_isfunction(state_, -1)) {
        lua_pop(state_, 2);
        return true;
    }

    lua_pushnumber(state_, delta_time);

    if (lua_pcall(state_, 1, 0, 0) != LUA_OK) {
        last_error_ = lua_tostring(state_, -1);
        lua_pop(state_, 2);
        return false;
    }

    lua_pop(state_, 1);
    last_error_.clear();
    return true;
}

void ScriptRuntime::destroy_instance(int instance_reference) {
    if (state_ && instance_reference != LUA_NOREF) {
        luaL_unref(state_, LUA_REGISTRYINDEX, instance_reference);
    }
}

const std::string& ScriptRuntime::last_error() const noexcept {
    return last_error_;
}

void ScriptRuntime::clear_error() {
    last_error_.clear();
}

// -----------------------------------------------------------------------------
// Object
// -----------------------------------------------------------------------------

int ScriptRuntime::lua_object_get_name(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    lua_pushstring(state, runtime->current_object_->name().c_str());
    return 1;
}

int ScriptRuntime::lua_object_set_name(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->set_name(luaL_checkstring(state, 1));
    }

    return 0;
}

int ScriptRuntime::lua_object_get_position(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        lua_pushnil(state);
        return 1;
    }

    push_vector(state, runtime->current_object_->transform().position);
    return 1;
}

int ScriptRuntime::lua_object_set_position(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->transform().position =
            read_vector(state, 1);
    }

    return 0;
}

int ScriptRuntime::lua_object_get_active(lua_State* state) {
    auto* runtime = from_state(state);

    lua_pushboolean(
        state,
        runtime && runtime->current_object_ &&
        runtime->current_object_->is_active()
    );

    return 1;
}

int ScriptRuntime::lua_object_set_active(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->current_object_) {
        runtime->current_object_->set_active(
            lua_toboolean(state, 1) != 0
        );
    }

    return 0;
}

// -----------------------------------------------------------------------------
// Input
// -----------------------------------------------------------------------------

int ScriptRuntime::lua_input_key_down(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->input_) {
        lua_pushboolean(state, false);
        return 1;
    }

    const auto key = static_cast<KeyCode>(
        luaL_checkinteger(state, 1)
    );

    lua_pushboolean(state, runtime->input_->key_down(key));
    return 1;
}

int ScriptRuntime::lua_input_key_pressed(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->input_) {
        lua_pushboolean(state, false);
        return 1;
    }

    const auto key = static_cast<KeyCode>(
        luaL_checkinteger(state, 1)
    );

    lua_pushboolean(state, runtime->input_->key_pressed(key));
    return 1;
}

int ScriptRuntime::lua_input_key_released(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->input_) {
        lua_pushboolean(state, false);
        return 1;
    }

    const auto key = static_cast<KeyCode>(
        luaL_checkinteger(state, 1)
    );

    lua_pushboolean(state, runtime->input_->key_released(key));
    return 1;
}

// -----------------------------------------------------------------------------
// Audio
// -----------------------------------------------------------------------------

int ScriptRuntime::lua_audio_play(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->audio_) {
        return 0;
    }

    const char* path = luaL_checkstring(state, 1);
    auto clip = runtime->audio_->load(path);

    if (clip) {
        runtime->audio_->play(clip);
    }

    return 0;
}

int ScriptRuntime::lua_audio_play_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->audio_) {
        return 0;
    }

    const char* path = luaL_checkstring(state, 1);
    const bool looping = lua_toboolean(state, 2) != 0;

    auto clip = runtime->audio_->load(path);

    if (clip) {
        runtime->audio_->play_music(clip, looping);
    }

    return 0;
}

int ScriptRuntime::lua_audio_stop_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        runtime->audio_->stop_music();
    }

    return 0;
}

int ScriptRuntime::lua_audio_pause_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        runtime->audio_->pause_music();
    }

    return 0;
}

int ScriptRuntime::lua_audio_resume_music(lua_State* state) {
    auto* runtime = from_state(state);

    if (runtime && runtime->audio_) {
        runtime->audio_->resume_music();
    }

    return 0;
}

// -----------------------------------------------------------------------------
// Scene
// -----------------------------------------------------------------------------

int ScriptRuntime::lua_scene_load(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->scenes_) {
        return 0;
    }

    runtime->scenes_->set_active_scene(luaL_checkstring(state, 1));
    return 0;
}

int ScriptRuntime::lua_scene_create_object(lua_State* state) {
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

int ScriptRuntime::lua_scene_destroy_object(lua_State* state) {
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

// -----------------------------------------------------------------------------
// Physics
// -----------------------------------------------------------------------------

int ScriptRuntime::lua_physics_apply_force(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        return 0;
    }

    auto* body = runtime->current_object_->get_component<PhysicsBody>();

    if (body) {
        body->apply_force(read_vector(state, 1));
    }

    return 0;
}

int ScriptRuntime::lua_physics_apply_impulse(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        return 0;
    }

    auto* body = runtime->current_object_->get_component<PhysicsBody>();

    if (body) {
        body->apply_impulse(read_vector(state, 1));
    }

    return 0;
}

int ScriptRuntime::lua_physics_set_velocity(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->current_object_) {
        return 0;
    }

    auto* body = runtime->current_object_->get_component<PhysicsBody>();

    if (body) {
        body->set_velocity(read_vector(state, 1));
    }

    return 0;
}

// -----------------------------------------------------------------------------
// Time and assets
// -----------------------------------------------------------------------------

int ScriptRuntime::lua_time_delta(lua_State* state) {
    auto* runtime = from_state(state);

    lua_pushnumber(
        state,
        runtime ? runtime->current_delta_ : 0.0f
    );

    return 1;
}

int ScriptRuntime::lua_assets_load_audio(lua_State* state) {
    auto* runtime = from_state(state);

    if (!runtime || !runtime->audio_) {
        lua_pushboolean(state, false);
        return 1;
    }

    auto clip = runtime->audio_->load(luaL_checkstring(state, 1));

    lua_pushboolean(state, clip != nullptr);
    return 1;
}

} // namespace sao
