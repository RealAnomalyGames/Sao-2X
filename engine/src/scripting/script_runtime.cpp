#include "sao/scripting/script_runtime.hpp"

#include "sao/input/input_manager.hpp"
#include "sao/audio/audio_manager.hpp"
#include "sao/physics/physics_body.hpp"
#include "sao/scene/scene_manager.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/ui/ui.hpp"

#include <lua.hpp>

#include <fstream>
#include <sstream>
#include <unordered_map>

namespace sao {

ScriptRuntime* ScriptRuntime::active_runtime_ = nullptr;

namespace {

int lua_object_id(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;
    if (!runtime || !runtime->active_context_.object) {
        lua_pushnil(state);
        return 1;
    }

    lua_pushinteger(
        state,
        static_cast<lua_Integer>(
            runtime->active_context_.object->id()
        )
    );
    return 1;
}

int lua_object_name(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;
    if (!runtime || !runtime->active_context_.object) {
        lua_pushnil(state);
        return 1;
    }

    const auto& name = runtime->active_context_.object->name();
    lua_pushlstring(state, name.c_str(), name.size());
    return 1;
}

int lua_input_key_down(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->input_ ||
        !lua_isstring(state, 1)) {
        lua_pushboolean(state, false);
        return 1;
    }

    const std::string key = lua_tostring(state, 1);

    static const std::unordered_map<std::string, KeyCode> keys = {
        {"W", KeyCode::W},
        {"A", KeyCode::A},
        {"S", KeyCode::S},
        {"D", KeyCode::D},
        {"SPACE", KeyCode::Space},
        {"ENTER", KeyCode::Enter},
        {"ESCAPE", KeyCode::Escape},
        {"UP", KeyCode::Up},
        {"DOWN", KeyCode::Down},
        {"LEFT", KeyCode::Left},
        {"RIGHT", KeyCode::Right}
    };

    const auto it = keys.find(key);

    lua_pushboolean(
        state,
        it != keys.end() && runtime->input_->key_down(it->second)
    );

    return 1;
}

int lua_input_key_pressed(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->input_ ||
        !lua_isstring(state, 1)) {
        lua_pushboolean(state, false);
        return 1;
    }

    const std::string key = lua_tostring(state, 1);

    static const std::unordered_map<std::string, KeyCode> keys = {
        {"W", KeyCode::W},
        {"A", KeyCode::A},
        {"S", KeyCode::S},
        {"D", KeyCode::D},
        {"SPACE", KeyCode::Space},
        {"ENTER", KeyCode::Enter},
        {"ESCAPE", KeyCode::Escape},
        {"UP", KeyCode::Up},
        {"DOWN", KeyCode::Down},
        {"LEFT", KeyCode::Left},
        {"RIGHT", KeyCode::Right}
    };

    const auto it = keys.find(key);

    lua_pushboolean(
        state,
        it != keys.end() && runtime->input_->key_pressed(it->second)
    );

    return 1;
}

int lua_audio_play(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->audio_ ||
        !lua_isstring(state, 1)) {
        lua_pushboolean(state, false);
        return 1;
    }

    const std::string path = lua_tostring(state, 1);
    auto clip = runtime->audio_->load(path);

    if (!clip) {
        lua_pushboolean(state, false);
        return 1;
    }

    auto channel = runtime->audio_->play(clip);
    lua_pushboolean(state, channel.is_valid());

    return 1;
}

int lua_audio_play_music(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->audio_ ||
        !lua_isstring(state, 1)) {
        lua_pushboolean(state, false);
        return 1;
    }

    const std::string path = lua_tostring(state, 1);
    const bool looping =
        lua_isnoneornil(state, 2) || lua_toboolean(state, 2);

    auto clip = runtime->audio_->load(path);

    if (!clip) {
        lua_pushboolean(state, false);
        return 1;
    }

    auto channel = runtime->audio_->play_music(clip, looping);
    lua_pushboolean(state, channel.is_valid());

    return 1;
}

int lua_audio_stop_music(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (runtime && runtime->audio_) {
        runtime->audio_->stop_music();
    }

    return 0;
}

int lua_audio_pause_music(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (runtime && runtime->audio_) {
        runtime->audio_->pause_music();
    }

    return 0;
}

int lua_audio_resume_music(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (runtime && runtime->audio_) {
        runtime->audio_->resume_music();
    }

    return 0;
}

int lua_audio_set_master_volume(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (runtime && runtime->audio_ && lua_isnumber(state, 1)) {
        runtime->audio_->set_master_volume(
            static_cast<float>(lua_tonumber(state, 1))
        );
    }

    return 0;
}

int lua_scene_load(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->scenes_ ||
        !lua_isstring(state, 1)) {
        lua_pushboolean(state, false);
        return 1;
    }

    const std::string name = lua_tostring(state, 1);

    const bool result =
        runtime->scenes_->set_active_scene(name);

    lua_pushboolean(state, result);
    return 1;
}

int lua_scene_create_object(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->active_context_.scene) {
        lua_pushnil(state);
        return 1;
    }

    std::string name = "GameObject";

    if (lua_isstring(state, 1)) {
        name = lua_tostring(state, 1);
    }

    GameObject& object =
        runtime->active_context_.scene->create_object(name);

    lua_pushinteger(
        state,
        static_cast<lua_Integer>(object.id())
    );

    return 1;
}

int lua_physics_apply_force(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->active_context_.object ||
        !lua_isnumber(state, 1) ||
        !lua_isnumber(state, 2) ||
        !lua_isnumber(state, 3)) {
        return 0;
    }

    auto* body =
        runtime->active_context_.object->get_component<PhysicsBody>();

    if (!body) {
        return 0;
    }

    body->apply_force({
        static_cast<float>(lua_tonumber(state, 1)),
        static_cast<float>(lua_tonumber(state, 2)),
        static_cast<float>(lua_tonumber(state, 3))
    });

    return 0;
}

int lua_physics_apply_impulse(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->active_context_.object ||
        !lua_isnumber(state, 1) ||
        !lua_isnumber(state, 2) ||
        !lua_isnumber(state, 3)) {
        return 0;
    }

    auto* body =
        runtime->active_context_.object->get_component<PhysicsBody>();

    if (!body) {
        return 0;
    }

    body->apply_impulse({
        static_cast<float>(lua_tonumber(state, 1)),
        static_cast<float>(lua_tonumber(state, 2)),
        static_cast<float>(lua_tonumber(state, 3))
    });

    return 0;
}

int lua_physics_set_velocity(lua_State* state) {
    auto* runtime = ScriptRuntime::active_runtime_;

    if (!runtime || !runtime->active_context_.object ||
        !lua_isnumber(state, 1) ||
        !lua_isnumber(state, 2) ||
        !lua_isnumber(state, 3)) {
        return 0;
    }

    auto* body =
        runtime->active_context_.object->get_component<PhysicsBody>();

    if (!body) {
        return 0;
    }

    body->set_velocity({
        static_cast<float>(lua_tonumber(state, 1)),
        static_cast<float>(lua_tonumber(state, 2)),
        static_cast<float>(lua_tonumber(state, 3))
    });

    return 0;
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
    }

    lua_pushcfunction(state, function);
    lua_setfield(state, -2, name);
    lua_setglobal(state, table);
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

    active_runtime_ = this;

    if (!register_api()) {
        shutdown();
        return false;
    }

    return true;
}

void ScriptRuntime::shutdown() {
    if (state_) {
        lua_close(state_);
        state_ = nullptr;
    }

    if (active_runtime_ == this) {
        active_runtime_ = nullptr;
    }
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

void ScriptRuntime::set_ui_manager(UIManager* manager) noexcept {
    ui_ = manager;
}

void ScriptRuntime::set_asset_pipeline(AssetPipeline* pipeline) noexcept {
    assets_ = pipeline;
}

bool ScriptRuntime::register_api() {
    if (!state_) {
        return false;
    }

    register_function(state_, "Object", "get_id", lua_object_id);
    register_function(state_, "Object", "get_name", lua_object_name);

    register_function(state_, "Input", "is_key_down", lua_input_key_down);
    register_function(state_, "Input", "is_key_pressed", lua_input_key_pressed);

    register_function(state_, "Audio", "play", lua_audio_play);
    register_function(state_, "Audio", "play_music", lua_audio_play_music);
    register_function(state_, "Audio", "stop_music", lua_audio_stop_music);
    register_function(state_, "Audio", "pause_music", lua_audio_pause_music);
    register_function(state_, "Audio", "resume_music", lua_audio_resume_music);
    register_function(state_, "Audio", "set_master_volume", lua_audio_set_master_volume);

    register_function(state_, "Scene", "load", lua_scene_load);
    register_function(state_, "Scene", "create_object", lua_scene_create_object);

    register_function(state_, "Physics", "apply_force", lua_physics_apply_force);
    register_function(state_, "Physics", "apply_impulse", lua_physics_apply_impulse);
    register_function(state_, "Physics", "set_velocity", lua_physics_set_velocity);

    return true;
}

bool ScriptRuntime::execute_string(
    const std::string& source,
    const std::string& chunk_name
) {
    if (!state_ && !initialize()) {
        return false;
    }

    active_runtime_ = this;

    if (luaL_loadbuffer(
            state_,
            source.c_str(),
            source.size(),
            chunk_name.c_str()) != LUA_OK) {
        return report_lua_error("Loading Lua chunk");
    }

    if (lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        return report_lua_error("Executing Lua chunk");
    }

    return true;
}

bool ScriptRuntime::execute_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        last_error_ = "Could not open script file: " + path;
        return false;
    }

    std::ostringstream contents;
    contents << file.rdbuf();

    return execute_string(contents.str(), path);
}

int ScriptRuntime::create_instance(
    const std::string& source,
    GameObject* object,
    Scene* scene
) {
    if (!state_ && !initialize()) {
        return LUA_NOREF;
    }

    active_runtime_ = this;
    active_context_ = {object, scene};

    if (luaL_loadbuffer(
            state_,
            source.c_str(),
            source.size(),
            "Sao2XScript") != LUA_OK) {
        report_lua_error("Loading script instance");
        return LUA_NOREF;
    }

    const int chunk = lua_gettop(state_);

    lua_newtable(state_);
    const int environment = lua_gettop(state_);

    lua_newtable(state_);
    lua_getglobal(state_, "_G");
    lua_setfield(state_, -2, "__index");
    lua_setmetatable(state_, environment);

    push_engine_api(active_context_);
    lua_setfield(state_, environment, "Object");

    lua_getglobal(state_, "Input");
    lua_setfield(state_, environment, "Input");

    lua_getglobal(state_, "Audio");
    lua_setfield(state_, environment, "Audio");

    lua_getglobal(state_, "Scene");
    lua_setfield(state_, environment, "Scene");

    lua_getglobal(state_, "Physics");
    lua_setfield(state_, environment, "Physics");

    lua_pushvalue(state_, environment);
    lua_setupvalue(state_, chunk, 1);

    if (lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        report_lua_error("Executing script instance");
        lua_pop(state_, 1);
        return LUA_NOREF;
    }

    lua_pushvalue(state_, environment);
    const int reference = luaL_ref(state_, LUA_REGISTRYINDEX);

    lua_pop(state_, 1);

    return reference;
}

void ScriptRuntime::push_engine_api(const Context& context) {
    lua_newtable(state_);

    if (!context.object) {
        return;
    }

    const auto& transform = context.object->transform();

    lua_pushinteger(state_, static_cast<lua_Integer>(context.object->id()));
    lua_setfield(state_, -2, "id");

    lua_pushstring(state_, context.object->name().c_str());
    lua_setfield(state_, -2, "name");

    lua_newtable(state_);
    lua_pushnumber(state_, transform.position.x);
    lua_setfield(state_, -2, "x");
    lua_pushnumber(state_, transform.position.y);
    lua_setfield(state_, -2, "y");
    lua_pushnumber(state_, transform.position.z);
    lua_setfield(state_, -2, "z");
    lua_setfield(state_, -2, "position");

    lua_newtable(state_);
    lua_pushnumber(state_, transform.rotation.x);
    lua_setfield(state_, -2, "x");
    lua_pushnumber(state_, transform.rotation.y);
    lua_setfield(state_, -2, "y");
    lua_pushnumber(state_, transform.rotation.z);
    lua_setfield(state_, -2, "z");
    lua_setfield(state_, -2, "rotation");

    lua_newtable(state_);
    lua_pushnumber(state_, transform.scale.x);
    lua_setfield(state_, -2, "x");
    lua_pushnumber(state_, transform.scale.y);
    lua_setfield(state_, -2, "y");
    lua_pushnumber(state_, transform.scale.z);
    lua_setfield(state_, -2, "z");
    lua_setfield(state_, -2, "scale");
}

void ScriptRuntime::synchronize_object_from_lua(
    int environment,
    GameObject* object
) {
    if (!object || !state_) {
        return;
    }

    environment = lua_absindex(state_, environment);

    lua_getfield(state_, environment, "Object");

    if (!lua_istable(state_, -1)) {
        lua_pop(state_, 1);
        return;
    }

    const int object_table = lua_gettop(state_);

    auto read_vector = [&](const char* name, Vector3& vector) {
        lua_getfield(state_, object_table, name);

        if (lua_istable(state_, -1)) {
            lua_getfield(state_, -1, "x");
            if (lua_isnumber(state_, -1)) {
                vector.x = static_cast<float>(lua_tonumber(state_, -1));
            }
            lua_pop(state_, 1);

            lua_getfield(state_, -1, "y");
            if (lua_isnumber(state_, -1)) {
                vector.y = static_cast<float>(lua_tonumber(state_, -1));
            }
            lua_pop(state_, 1);

            lua_getfield(state_, -1, "z");
            if (lua_isnumber(state_, -1)) {
                vector.z = static_cast<float>(lua_tonumber(state_, -1));
            }
            lua_pop(state_, 1);
        }

        lua_pop(state_, 1);
    };

    auto& transform = object->transform();

    read_vector("position", transform.position);
    read_vector("rotation", transform.rotation);
    read_vector("scale", transform.scale);

    lua_pop(state_, 1);
}

bool ScriptRuntime::call_start(int instance) {
    return run_callback(instance, "start");
}

bool ScriptRuntime::call_update(int instance, float delta_time) {
    return run_callback(instance, "update", delta_time);
}

bool ScriptRuntime::call_collision(int instance, GameObject* other) {
    return run_callback(instance, "on_collision", 0.0f, other);
}

bool ScriptRuntime::run_callback(
    int instance,
    const char* function,
    float delta_time,
    GameObject* other
) {
    if (!state_ || instance == LUA_NOREF) {
        return false;
    }

    active_runtime_ = this;

    lua_rawgeti(state_, LUA_REGISTRYINDEX, instance);

    if (!lua_istable(state_, -1)) {
        lua_pop(state_, 1);
        return false;
    }

    const int environment = lua_gettop(state_);

    lua_getfield(state_, environment, function);

    if (!lua_isfunction(state_, -1)) {
        lua_pop(state_, 2);
        return true;
    }

    int arguments = 0;

    if (std::string(function) == "update") {
        lua_pushnumber(state_, delta_time);
        ++arguments;
    } else if (std::string(function) == "on_collision") {
        if (other) {
            lua_pushinteger(
                state_,
                static_cast<lua_Integer>(other->id())
            );
        } else {
            lua_pushnil(state_);
        }
        ++arguments;
    }

    if (lua_pcall(state_, arguments, 0, 0) != LUA_OK) {
        const bool result = report_lua_error(function);
        lua_pop(state_, 1);
        return result;
    }

    synchronize_object_from_lua(environment, active_context_.object);

    lua_pop(state_, 1);
    return true;
}

void ScriptRuntime::destroy_instance(int instance) {
    if (state_ && instance != LUA_NOREF) {
        luaL_unref(state_, LUA_REGISTRYINDEX, instance);
    }
}

bool ScriptRuntime::report_lua_error(const std::string& operation) {
    const char* message = lua_tostring(state_, -1);

    last_error_ = operation + ": " +
        (message ? message : "Unknown Lua error");

    lua_pop(state_, 1);
    return false;
}

const std::string& ScriptRuntime::last_error() const noexcept {
    return last_error_;
}

void ScriptRuntime::clear_error() noexcept {
    last_error_.clear();
}

} // namespace sao
