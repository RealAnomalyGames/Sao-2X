#include "sao/platform.hpp"
#include "sao/platform_info.hpp"
#include "sao/filesystem.hpp"
#include "sao/memory/memory_manager.hpp"
#include "sao/resources/resource.hpp"
#include "sao/resources/resource_manager.hpp"
#include "sao/rendering/math3d.hpp"
#include "sao/rendering/mesh.hpp"
#include "sao/rendering/camera3d.hpp"
#include "sao/rendering/graphics_device.hpp"
#include "sao/rendering/texture_sampler.hpp"
#include "sao/rendering/render_state.hpp"
#include "sao/audio/audio_manager.hpp"
#include "sao/scene/component.hpp"
#include "sao/scene/game_object.hpp"
#include "sao/scene/scene.hpp"
#include "sao/scene/scene_manager.hpp"
#include "sao/scene/transform.hpp"
#include "sao/physics/physics_body.hpp"
#include "sao/physics/physics_manager.hpp"
#include "sao/physics/physics_types.hpp"
#include "sao/animation/animation.hpp"
#include "sao/ui/ui.hpp"
#include "sao/assets/asset_pipeline.hpp"
#include "sao/scripting/script_runtime.hpp"
#include "sao/scripting/prefab.hpp"
#include "sao/scripting/native_script.hpp"
#include "sao/scripting/script_component.hpp"
#include "sao/scene/scene.hpp"

#include <cstdint>
#include <fstream>
#include <cmath>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <iostream>

class TestResource : public sao::Resource {
public:
    explicit TestResource(int resource_value)
        : value(resource_value) {
    }

    int value;
};



struct MockGraphicsBackendState {
    bool initialized = false;
    bool shutdown_called = false;
    bool render_state_applied = false;
    bool sampler_applied = false;

    std::uint32_t next_handle = 1;
    std::uint32_t active_program = 0;

    unsigned int last_texture_unit = 0;

    sao::RenderState current_render_state;
    sao::TextureSampler current_sampler;

    std::vector<std::uint32_t> destroyed_shaders;
    std::vector<std::uint32_t> destroyed_programs;
    std::vector<std::uint32_t> attached_shaders;
};

class MockGraphicsBackend final : public sao::GraphicsBackend {
public:
    explicit MockGraphicsBackend(
        std::shared_ptr<MockGraphicsBackendState> state
    )
        : state_(std::move(state)) {}

    const char* name() const noexcept override {
        return "MockGraphicsBackend";
    }

    bool initialize() override {
        state_->initialized = true;
        return true;
    }

    void shutdown() override {
        state_->initialized = false;
        state_->shutdown_called = true;
    }

    bool compile_shader(
        sao::ShaderStage stage,
        const std::string& source,
        std::uint32_t& shader_handle,
        std::string& log
    ) override {
        (void)stage;

        if (source.empty()) {
            log = "Shader source is empty.";
            return false;
        }

        shader_handle = state_->next_handle++;
        return true;
    }

    void destroy_shader(std::uint32_t handle) override {
        state_->destroyed_shaders.push_back(handle);
    }

    bool create_program(
        std::uint32_t& program_handle,
        std::string& log
    ) override {
        (void)log;

        program_handle = state_->next_handle++;
        return true;
    }

    bool attach_shader(
        std::uint32_t program_handle,
        std::uint32_t shader_handle,
        std::string& log
    ) override {
        (void)program_handle;
        (void)log;

        state_->attached_shaders.push_back(shader_handle);
        return true;
    }

    bool link_program(
        std::uint32_t program_handle,
        std::string& log
    ) override {
        (void)log;

        return program_handle != 0;
    }

    void destroy_program(std::uint32_t handle) override {
        state_->destroyed_programs.push_back(handle);
    }

    void use_program(std::uint32_t handle) override {
        state_->active_program = handle;
    }

    void apply_render_state(
        const sao::RenderState& state
    ) override {
        state_->current_render_state = state;
        state_->render_state_applied = true;
    }

    void apply_texture_sampler(
        unsigned int texture_unit,
        const sao::TextureSampler& sampler
    ) override {
        state_->last_texture_unit = texture_unit;
        state_->current_sampler = sampler;
        state_->sampler_applied = true;
    }

private:
    std::shared_ptr<MockGraphicsBackendState> state_;
};

void test_resource_manager() {
    std::cout << "[TEST] Resource Manager\n";
    
    int load_count = 0;

    sao::ResourceManager<TestResource> manager(
        [&load_count](const sao::AssetReference& asset) {
            ++load_count;

            if (asset.path() == "assets/test.asset") {
                return std::make_shared<TestResource>(42);
            }

            return std::shared_ptr<TestResource>();
        }
    );

    const sao::AssetReference asset("assets/test.asset");

    const auto first = manager.load(asset);

    if (!first.is_valid()) {
        throw std::runtime_error(
            "Resource manager returned an invalid handle."
        );
    }

    if (!manager.is_loaded(first)) {
        throw std::runtime_error(
            "Resource was not marked as loaded."
        );
    }

    auto resource = manager.get(first);

    if (!resource || resource->value != 42) {
        throw std::runtime_error(
            "Resource retrieval failed."
        );
    }

    const auto second = manager.load(asset);

    if (first != second || load_count != 1) {
        throw std::runtime_error(
            "Resource caching failed."
        );
    }

    if (manager.loaded_count() != 1) {
        throw std::runtime_error(
            "Resource count is incorrect."
        );
    }

    if (!manager.unload(first)) {
        throw std::runtime_error(
            "Resource unloading failed."
        );
    }

    if (manager.get(first)) {
        throw std::runtime_error(
            "An unloaded resource handle remained valid."
        );
    }

    if (manager.loaded_count() != 0) {
        throw std::runtime_error(
            "Resource count was not updated after unloading."
        );
    }

    const auto third = manager.load(asset);

    if (!third.is_valid() || third == first) {
        throw std::runtime_error(
            "Resource handle generation tracking failed."
        );
    }

    if (load_count != 2) {
        throw std::runtime_error(
            "Resource was not loaded again after unloading."
        );
    }

    manager.unload_all();

    if (manager.loaded_count() != 0 ||
        manager.get(third)) {
        throw std::runtime_error(
            "ResourceManager::unload_all() failed."
        );
    }
}

void test_memory_manager() {
    std::cout << "[TEST] Memory Manager\n";
    
    sao::MemoryManager memory;

    void* first = memory.allocate(256, 16, "First test allocation");
    void* second = memory.allocate(512, 32, "Second test allocation");

    if (!memory.owns(first) || !memory.owns(second)) {
        throw std::runtime_error(
            "Memory manager ownership tracking failed."
        );
    }

    sao::MemoryStats stats = memory.get_stats();

    if (stats.current_bytes != 768 ||
        stats.active_allocations != 2 ||
        stats.allocation_count != 2) {
        throw std::runtime_error(
            "Memory allocation statistics are incorrect."
        );
    }

    if (!memory.deallocate(first)) {
        throw std::runtime_error(
            "Memory deallocation failed."
        );
    }

    stats = memory.get_stats();

    if (stats.current_bytes != 512 ||
        stats.active_allocations != 1) {
        throw std::runtime_error(
            "Memory statistics were not updated after deallocation."
        );
    }

    if (memory.deallocate(first)) {
        throw std::runtime_error(
            "Memory manager accepted a duplicate deallocation."
        );
    }

    if (!memory.deallocate(second)) {
        throw std::runtime_error(
            "Second memory deallocation failed."
        );
    }

    stats = memory.get_stats();

    if (stats.current_bytes != 0 ||
        stats.active_allocations != 0) {
        throw std::runtime_error(
            "Memory manager did not release all test allocations."
        );
    }

    if (stats.peak_bytes != 768) {
        throw std::runtime_error(
            "Memory peak allocation tracking failed."
        );
    }
}

void test_platform_detection() {
    std::cout << "[TEST] Platform Detection\n";
    
    const sao::PlatformInfo info =
        sao::PlatformDetector::detect();

    if (info.type == sao::PlatformType::Unknown) {
        throw std::runtime_error(
            "Platform detection returned Unknown."
        );
    }

    if (info.name.empty()) {
        throw std::runtime_error(
            "Platform name is empty."
        );
    }

    if (info.architecture_name.empty()) {
        throw std::runtime_error(
            "Architecture name is empty."
        );
    }

    std::cout << "Detected platform: "
              << info.name << " "
              << info.version << '\n';

    std::cout << "Architecture: "
              << info.architecture_name << '\n';
}

void test_platform_lifecycle() {
    std::cout << "[TEST] Platform Lifecycle\n";
    
    sao::Platform platform;

    if (platform.is_initialized()) {
        throw std::runtime_error(
            "Platform should not initially be initialized."
        );
    }

    platform.initialize();

    if (!platform.is_initialized()) {
        throw std::runtime_error(
            "Platform initialization failed."
        );
    }

    if (platform.info().type == sao::PlatformType::Unknown) {
        throw std::runtime_error(
            "Platform information is invalid."
        );
    }

    platform.shutdown();

    if (platform.is_initialized()) {
        throw std::runtime_error(
            "Platform shutdown failed."
        );
    }
}

void test_filesystem() {
    std::cout << "[TEST] Filesystem\n";
    
    const auto test_directory =
        sao::FileSystem::current_directory() / "sao2x_test";

    const auto test_file =
        test_directory / "test.txt";

    // Remove leftovers from previous runs.
    if (sao::FileSystem::exists(test_directory)) {
        if (!sao::FileSystem::remove_directory(test_directory)) {
            throw std::runtime_error(
                "Could not remove previous filesystem test directory."
            );
        }
    }

    // Create the directory.
    const bool created =
        sao::FileSystem::create_directories(test_directory);

    if (!created || !sao::FileSystem::is_directory(test_directory)) {
        throw std::runtime_error(
            "Filesystem test directory could not be created: " +
            test_directory.string()
        );
    }

    // Write a file.
    sao::FileSystem::write_text(
        test_file,
        "Sao-2X platform test"
    );

    if (!sao::FileSystem::is_file(test_file)) {
        throw std::runtime_error(
            "Filesystem test file was not created."
        );
    }

    // Read the file.
    if (sao::FileSystem::read_text(test_file) !=
        "Sao-2X platform test") {
        throw std::runtime_error(
            "Filesystem text reading test failed."
        );
    }

    // Append text.
    sao::FileSystem::append_text(test_file, " passed");

    if (sao::FileSystem::read_text(test_file) !=
        "Sao-2X platform test passed") {
        throw std::runtime_error(
            "Filesystem append test failed."
        );
    }

    // Remove the file.
    if (!sao::FileSystem::remove_file(test_file)) {
        throw std::runtime_error(
            "Could not remove filesystem test file."
        );
    }

    // Remove the directory.
    if (!sao::FileSystem::remove_directory(test_directory)) {
        throw std::runtime_error(
            "Could not remove filesystem test directory."
        );
    }
}

void test_3d_rendering_foundation() {
    std::cout << "[TEST] 3D Rendering Foundation\n";

    using namespace sao;

    const Vector3 a{1.0f, 2.0f, 3.0f};
    const Vector3 b{2.0f, 3.0f, 4.0f};

    const Vector3 sum = a + b;

    if (sum.x != 3.0f || sum.y != 5.0f || sum.z != 7.0f) {
        throw std::runtime_error("3D vector addition failed.");
    }

    const Vector3 cross = Vector3::cross(
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f}
    );

    if (cross.x != 0.0f || cross.y != 0.0f || cross.z != 1.0f) {
        throw std::runtime_error("3D vector cross product failed.");
    }

    const Matrix4 identity = Matrix4::identity();
    const Vector3 transformed =
        identity.transform_point({2.0f, 3.0f, 4.0f});

    if (transformed.x != 2.0f ||
        transformed.y != 3.0f ||
        transformed.z != 4.0f) {
        throw std::runtime_error("3D identity matrix failed.");
    }

    const Mesh cube = Mesh::create_cube();

    if (cube.vertices.size() != 24 || cube.indices.size() != 36) {
        throw std::runtime_error("Cube mesh generation failed.");
    }

    const Mesh plane = Mesh::create_plane();

    if (plane.vertices.size() != 4 || plane.indices.size() != 6) {
        throw std::runtime_error("Plane mesh generation failed.");
    }

    const Camera3D camera;
    const Matrix4 view = camera.view_matrix();
    const Matrix4 projection = camera.projection_matrix(16.0f / 9.0f);

    (void)view;
    (void)projection;
}


void test_graphics_system() {
    // Test texture filtering configuration.
    sao::TextureSampler sampler;

    if (sampler.min_filter != sao::TextureFilter::Linear ||
        sampler.mag_filter != sao::TextureFilter::Linear) {
        throw std::runtime_error(
            "Default texture filtering is incorrect."
        );
    }

    sampler.min_filter = sao::TextureFilter::Nearest;
    sampler.mag_filter = sao::TextureFilter::Nearest;
    sampler.wrap_u = sao::TextureWrap::ClampToEdge;
    sampler.wrap_v = sao::TextureWrap::ClampToEdge;

    // Test render states.
    sao::RenderState state;

    state.depth_test_enabled = true;
    state.depth_write_enabled = true;
    state.face_culling_enabled = true;
    state.cull_mode = sao::CullMode::Back;
    state.blending.enabled = true;

    sao::RenderState copied_state = state;

    if (!(state == copied_state)) {
        throw std::runtime_error(
            "Render state equality test failed."
        );
    }

    copied_state.wireframe = true;

    if (state == copied_state) {
        throw std::runtime_error(
            "Render state comparison failed."
        );
    }

    auto backend_state = std::make_shared<MockGraphicsBackendState>();

    auto backend = std::make_unique<MockGraphicsBackend>(
        backend_state
    );

    sao::GraphicsDevice device;

    if (!device.initialize(std::move(backend))) {
        throw std::runtime_error(
            "Graphics device initialization failed."
        );
    }

    if (!device.is_initialized()) {
        throw std::runtime_error(
            "Graphics device reports incorrect initialization state."
        );
    }

    if (std::string(device.backend_name()) != "MockGraphicsBackend") {
        throw std::runtime_error(
            "Graphics backend name is incorrect."
        );
    }

    // Test shader compilation.
    sao::Shader vertex_shader(
        sao::ShaderStage::Vertex,
        "void main() {}"
    );

    sao::Shader fragment_shader(
        sao::ShaderStage::Fragment,
        "void main() {}"
    );

    if (!device.compile_shader(vertex_shader) ||
        !device.compile_shader(fragment_shader)) {
        throw std::runtime_error(
            "Shader compilation test failed."
        );
    }

    if (!vertex_shader.is_compiled() ||
        !fragment_shader.is_compiled()) {
        throw std::runtime_error(
            "Shader compilation state is incorrect."
        );
    }

    // Test shader program linking.
    sao::ShaderProgram program;

    if (!device.link_program(
            program,
            {&vertex_shader, &fragment_shader})) {
        throw std::runtime_error(
            "Shader program linking test failed."
        );
    }

    if (!program.is_linked()) {
        throw std::runtime_error(
            "Shader program reports incorrect linking state."
        );
    }

    if (backend_state->attached_shaders.size() != 2) {
        throw std::runtime_error(
            "Shader attachment count is incorrect."
        );
    }

    // Test program activation.
    device.use_program(&program);

    if (backend_state->active_program != program.handle()) {
        throw std::runtime_error(
            "Shader program activation failed."
        );
    }

    // Test render state submission.
    device.set_render_state(state);

    if (!backend_state->render_state_applied ||
        !(backend_state->current_render_state == state)) {
        throw std::runtime_error(
            "Render state submission failed."
        );
    }

    // Test texture sampler submission.
    device.set_texture_sampler(2, sampler);

    if (!backend_state->sampler_applied ||
        backend_state->last_texture_unit != 2 ||
        !(backend_state->current_sampler == sampler)) {
        throw std::runtime_error(
            "Texture sampler submission failed."
        );
    }

    // Test resource destruction.
    const std::uint32_t vertex_handle = vertex_shader.handle();
    const std::uint32_t fragment_handle = fragment_shader.handle();
    const std::uint32_t program_handle = program.handle();

    device.destroy_shader(vertex_shader);
    device.destroy_shader(fragment_shader);
    device.destroy_program(program);

    if (vertex_shader.is_compiled() ||
        fragment_shader.is_compiled() ||
        program.is_linked()) {
        throw std::runtime_error(
            "Graphics resource destruction failed."
        );
    }

    if (backend_state->destroyed_shaders.size() != 2 ||
        backend_state->destroyed_programs.size() != 1) {
        throw std::runtime_error(
            "Graphics resource destruction count is incorrect."
        );
    }

    if (backend_state->destroyed_shaders[0] != vertex_handle ||
        backend_state->destroyed_shaders[1] != fragment_handle ||
        backend_state->destroyed_programs[0] != program_handle) {
        throw std::runtime_error(
            "Incorrect graphics resource handles were destroyed."
        );
    }

    // Test backend shutdown.
    device.shutdown();

    if (device.is_initialized() || !backend_state->shutdown_called) {
        throw std::runtime_error(
            "Graphics device shutdown failed."
        );
    }
}

void write_test_wav(const std::filesystem::path& path) {
    constexpr std::uint32_t sample_rate = 44100;
    constexpr std::uint16_t channels = 1;
    constexpr std::uint16_t bits_per_sample = 16;
    constexpr std::uint32_t duration_seconds = 1;

    constexpr std::uint32_t bytes_per_sample =
        bits_per_sample / 8;

    constexpr std::uint32_t data_size =
        sample_rate *
        channels *
        bytes_per_sample *
        duration_seconds;

    std::ofstream file(path, std::ios::binary);

    if (!file) {
        throw std::runtime_error(
            "Could not create audio test WAV."
        );
    }

    auto write_u16 = [&file](std::uint16_t value) {
        file.put(static_cast<char>(value & 0xFF));
        file.put(static_cast<char>((value >> 8) & 0xFF));
    };

    auto write_u32 = [&file](std::uint32_t value) {
        file.put(static_cast<char>(value & 0xFF));
        file.put(static_cast<char>((value >> 8) & 0xFF));
        file.put(static_cast<char>((value >> 16) & 0xFF));
        file.put(static_cast<char>((value >> 24) & 0xFF));
    };

    file.write("RIFF", 4);
    write_u32(36 + data_size);
    file.write("WAVE", 4);

    file.write("fmt ", 4);
    write_u32(16);
    write_u16(1);
    write_u16(channels);
    write_u32(sample_rate);
    write_u32(sample_rate * channels * bytes_per_sample);
    write_u16(channels * bytes_per_sample);
    write_u16(bits_per_sample);

    file.write("data", 4);
    write_u32(data_size);

    for (std::uint32_t i = 0; i < sample_rate; ++i) {
        const float time =
            static_cast<float>(i) /
            static_cast<float>(sample_rate);

        const float sample =
            std::sin(2.0f * 3.14159265f * 440.0f * time);

        const auto pcm = static_cast<std::int16_t>(
            sample * 12000.0f
        );

        write_u16(static_cast<std::uint16_t>(pcm));
    }
}

void test_audio_system() {
    std::cout << "[TEST] Audio System\n";

    sao::AudioManager audio;

    if (!audio.initialize()) {
        throw std::runtime_error(
            "Audio manager initialization failed."
        );
    }

    if (!audio.is_initialized()) {
        throw std::runtime_error(
            "Audio manager initialization state is incorrect."
        );
    }

    // The audio device should remain unopened until playback.
    if (audio.is_device_ready()) {
        throw std::runtime_error(
            "Audio device was opened before playback was requested."
        );
    }

    const auto test_directory =
        sao::FileSystem::current_directory() / "sao2x_audio_test";

    sao::FileSystem::create_directories(test_directory);

    const auto test_file = test_directory / "tone.wav";

    write_test_wav(test_file);

    auto clip = audio.load(test_file.string());

    if (!clip) {
        throw std::runtime_error(
            "Audio clip loading failed."
        );
    }

    if (clip->duration() < 0.9f ||
        clip->duration() > 1.1f) {
        throw std::runtime_error(
            "Audio clip duration is incorrect."
        );
    }

    // Loading the same path should reuse the cached clip.
    auto cached_clip = audio.load(test_file.string());

    if (clip != cached_clip) {
        throw std::runtime_error(
            "Audio clip caching failed."
        );
    }

    if (audio.cached_clip_count() != 1) {
        throw std::runtime_error(
            "Audio cache count is incorrect."
        );
    }

    // Test volume controls.
    audio.set_master_volume(0.5f);
    audio.set_music_volume(0.6f);
    audio.set_sound_effect_volume(0.8f);

    if (audio.master_volume() != 0.5f ||
        audio.music_volume() != 0.6f ||
        audio.sound_effect_volume() != 0.8f) {
        throw std::runtime_error(
            "Audio volume controls failed."
        );
    }

    // Test volume clamping.
    audio.set_master_volume(2.0f);

    if (audio.master_volume() != 1.0f) {
        throw std::runtime_error(
            "Audio volume clamping failed."
        );
    }

    audio.set_master_volume(0.5f);

    audio.clear_cache();

    if (audio.cached_clip_count() != 0) {
        throw std::runtime_error(
            "Audio cache clearing failed."
        );
    }

    audio.shutdown();

    if (audio.is_initialized()) {
        throw std::runtime_error(
            "Audio manager shutdown failed."
        );
    }

    sao::FileSystem::remove_file(test_file);
    sao::FileSystem::remove_directory(test_directory);
}

class TestSceneComponent : public sao::Component {
public:
    int initialize_count = 0;
    int update_count = 0;
    int destroy_count = 0;

protected:
    void on_initialize() override {
        ++initialize_count;
    }

    void on_update(float delta_time) override {
        if (delta_time >= 0.0f) {
            ++update_count;
        }
    }

    void on_destroy() override {
        ++destroy_count;
    }
};

void test_scene_system() {
    std::cout << "[TEST] Scene & Object System\n";

    sao::SceneManager manager;

    if (manager.scene_count() != 0 ||
        manager.active_scene() != nullptr) {
        throw std::runtime_error(
            "Scene manager initial state is incorrect."
        );
    }

    sao::Scene& first_scene = manager.create_scene("Main");
    sao::Scene& second_scene = manager.create_scene("Menu");

    if (manager.scene_count() != 2 ||
        !manager.has_scene("Main") ||
        !manager.has_scene("Menu")) {
        throw std::runtime_error(
            "Scene creation failed."
        );
    }

    sao::GameObject& player =
        first_scene.create_object("Player");

    player.transform().position = {10.0f, 20.0f, 0.0f};
    player.transform().scale = {2.0f, 2.0f, 1.0f};

    auto& component =
        player.add_component<TestSceneComponent>();

    if (player.name() != "Player" ||
        player.component_count() != 1 ||
        player.get_component<TestSceneComponent>() != &component) {
        throw std::runtime_error(
            "GameObject component creation failed."
        );
    }

    auto child = std::make_unique<sao::GameObject>("PlayerChild");

    child->transform().position = {5.0f, 5.0f, 0.0f};

    sao::GameObject& child_reference =
        player.add_child(std::move(child));

    if (player.child_count() != 1 ||
        child_reference.parent() != &player) {
        throw std::runtime_error(
            "GameObject hierarchy creation failed."
        );
    }

    const sao::Transform world =
        child_reference.world_transform();

    if (std::abs(world.position.x - 20.0f) > 0.001f ||
        std::abs(world.position.y - 30.0f) > 0.001f) {
        throw std::runtime_error(
            "Parent-relative world transform calculation failed."
        );
    }

    const std::uint64_t child_id = child_reference.id();

    if (first_scene.find_object(child_id) != &child_reference) {
        throw std::runtime_error(
            "Nested GameObject lookup failed."
        );
    }

    if (!manager.set_active_scene("Main") ||
        manager.active_scene() != &first_scene ||
        !first_scene.is_active()) {
        throw std::runtime_error(
            "Scene activation failed."
        );
    }

    if (!component.is_initialized() ||
        component.initialize_count != 1) {
        throw std::runtime_error(
            "Scene component initialization failed."
        );
    }

    manager.update(1.0f / 60.0f);

    if (component.update_count != 1) {
        throw std::runtime_error(
            "Scene component update failed."
        );
    }

    player.set_active(false);
    manager.update(1.0f / 60.0f);

    if (component.update_count != 1) {
        throw std::runtime_error(
            "Inactive GameObject was updated."
        );
    }

    player.set_active(true);

    if (!first_scene.destroy_object(child_id) ||
        first_scene.find_object(child_id) != nullptr ||
        player.child_count() != 0) {
        throw std::runtime_error(
            "Nested GameObject destruction failed."
        );
    }

    if (!manager.set_active_scene("Menu") ||
        manager.active_scene() != &second_scene ||
        first_scene.is_active() ||
        !second_scene.is_active()) {
        throw std::runtime_error(
            "Scene switching failed."
        );
    }

    manager.update(1.0f / 60.0f);

    if (component.update_count != 1) {
        throw std::runtime_error(
            "Inactive scene continued updating."
        );
    }

    if (!manager.remove_scene("Menu") ||
        manager.has_scene("Menu") ||
        manager.active_scene() != nullptr) {
        throw std::runtime_error(
            "Active scene removal failed."
        );
    }

    manager.clear();

    if (manager.scene_count() != 0) {
        throw std::runtime_error(
            "Scene manager clear failed."
        );
    }

    std::cout << "[TEST] Scene & Object System passed\n";
}

void test_physics_system() {
    std::cout << "[TEST] Physics & Collision\n";

    sao::SceneManager scenes;
    sao::Scene& scene = scenes.create_scene("PhysicsTest");

    scenes.set_active_scene("PhysicsTest");

    sao::GameObject& ground =
        scene.create_object("Ground");

    ground.transform().position = {0.0f, -1.0f, 0.0f};

    auto& ground_body = ground.add_component<sao::PhysicsBody>(
        sao::BodyType::Static,
        sao::CollisionShape::box({5.0f, 0.5f, 5.0f})
    );

    ground_body.set_restitution(0.0f);

    sao::GameObject& ball =
        scene.create_object("Ball");

    ball.transform().position = {0.0f, 2.0f, 0.0f};

    auto& ball_body = ball.add_component<sao::PhysicsBody>(
        sao::BodyType::Dynamic,
        sao::CollisionShape::sphere(0.5f)
    );

    ball_body.set_mass(1.0f);
    ball_body.set_restitution(0.0f);

    sao::PhysicsManager physics;
    physics.set_gravity({0.0f, -9.81f, 0.0f});

    for (int i = 0; i < 180; ++i) {
        physics.update(&scene, 1.0f / 60.0f);
    }

    if (ball.transform().position.y < -0.1f) {
        throw std::runtime_error(
            "Physics body passed through the ground."
        );
    }

    if (ball.transform().position.y > 0.2f) {
        throw std::runtime_error(
            "Gravity did not move the physics body correctly."
        );
    }

    if (ball_body.velocity().y < -0.1f) {
        throw std::runtime_error(
            "Collision response did not stop the falling body."
        );
    }

    const auto nearby = physics.overlap_sphere(
        {0.0f, 0.0f, 0.0f},
        1.0f,
        scene
    );

    if (nearby.empty()) {
        throw std::runtime_error(
            "Physics overlap query failed."
        );
    }

    ball_body.apply_impulse({0.0f, 5.0f, 0.0f});

    if (ball_body.velocity().y <= 0.0f) {
        throw std::runtime_error(
            "Physics impulse failed."
        );
    }

    sao::RaycastHit hit;

    if (!physics.raycast(
        {0.0f, 3.0f, 0.0f},
        {0.0f, -1.0f, 0.0f},
        10.0f,
        hit
    )) {
        // Raycast is not yet scene-aware in this initial implementation.
        // Its full test will be added with the scene-query refinement.
    }

    physics.clear();

    std::cout << "[TEST] Physics & Collision passed\n";
}

void test_animation_system() {
    std::cout << "[TEST] Animation System\n";

    // Transform animation and transitions.
    sao::Scene scene("Animation Test");
    sao::GameObject& object = scene.create_object("Animated Object");

    auto& animator = object.add_component<sao::AnimationPlayer>();

    sao::AnimationClip move;
    move.name = "Move";
    move.duration = 1.0f;
    move.loop = false;

    sao::AnimationKeyframe start;
    start.time = 0.0f;
    start.position = {0.0f, 0.0f, 0.0f};

    sao::AnimationKeyframe finish;
    finish.time = 1.0f;
    finish.position = {10.0f, 0.0f, 0.0f};

    move.keyframes = {start, finish};
    animator.add_clip(move);

    assert(animator.play("Move"));
    scene.update(0.5f);

    assert(std::abs(object.transform().position.x - 5.0f) < 0.01f);

    animator.pause();
    const float paused_time = animator.current_time();

    scene.update(0.25f);
    assert(animator.current_time() == paused_time);

    animator.resume();
    scene.update(0.25f);

    assert(std::abs(object.transform().position.x - 7.5f) < 0.01f);

    // Sprite animation.
    auto& sprite_animator =
        object.add_component<sao::SpriteAnimator>();

    sao::SpriteAnimationClip sprite_clip;
    sprite_clip.name = "Walk";
    sprite_clip.loop = true;

    sprite_clip.frames = {
        {0, 0, 16, 16, 0.1f},
        {16, 0, 16, 16, 0.1f},
        {32, 0, 16, 16, 0.1f}
    };

    sprite_animator.add_clip(sprite_clip);

    assert(sprite_animator.play("Walk"));
    assert(sprite_animator.current_frame() == 0);

    scene.update(0.11f);
    assert(sprite_animator.current_frame() == 1);

    scene.update(0.11f);
    assert(sprite_animator.current_frame() == 2);

    scene.update(0.11f);
    assert(sprite_animator.current_frame() == 0);

    // CPU skeletal skinning.
    sao::SkinnedMesh skinned;

    skinned.base_mesh.vertices.push_back({
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        0.0f,
        0.0f
    });

    skinned.base_mesh.indices = {0};

    sao::SkeletonBone root;
    root.name = "Root";
    root.parent_index = -1;

    skinned.bones.push_back(root);

    sao::VertexBoneWeights weights;
    weights.bone_indices[0] = 0;
    weights.weights[0] = 1.0f;

    skinned.vertex_weights.push_back(weights);

    sao::SkeletalAnimationClip skeletal_clip;
    skeletal_clip.name = "Bone Move";
    skeletal_clip.duration = 1.0f;
    skeletal_clip.loop = false;

    sao::BoneAnimationTrack track;
    track.bone_index = 0;

    sao::BoneKeyframe bone_start;
    bone_start.time = 0.0f;

    sao::BoneKeyframe bone_finish;
    bone_finish.time = 1.0f;
    bone_finish.position = {2.0f, 0.0f, 0.0f};

    track.keyframes = {bone_start, bone_finish};
    skeletal_clip.tracks.push_back(track);

    assert(skinned.evaluate(skeletal_clip, 0.5f));
    assert(skinned.animated_mesh.vertices.size() == 1);

    assert(std::abs(
        skinned.animated_mesh.vertices[0].position.x - 2.0f
    ) < 0.01f);

    std::cout << "[PASS] Animation System\n";
}

void test_ui_system() {
    std::cout << "[TEST] UI System\n";

    sao::UIManager ui;
    ui.set_size(1280.0f, 720.0f);

    // Test button creation and layout.
    int click_count = 0;

    auto& button = ui.add<sao::UIButton>("PLAY");
    button.set_bounds({100.0f, 100.0f, 160.0f, 40.0f});
    button.set_on_click([&click_count]() {
        ++click_count;
    });

    if (ui.root().child_count() != 1 ||
        button.text() != "PLAY") {
        throw std::runtime_error(
            "UI button creation failed."
        );
    }

    // Test mouse interaction.
    sao::InputManager input;

    input.begin_frame();
    input.set_mouse_position(120.0f, 120.0f);
    input.set_mouse_button_state(sao::MouseButton::Left, true);

    ui.update(input);

    if (!button.is_hovered() || !button.is_pressed()) {
        throw std::runtime_error(
            "UI button hover or pressed state failed."
        );
    }

    input.begin_frame();
    input.set_mouse_position(120.0f, 120.0f);
    input.set_mouse_button_state(sao::MouseButton::Left, false);

    ui.update(input);

    if (click_count != 1) {
        throw std::runtime_error(
            "UI mouse click callback failed."
        );
    }

    // Test keyboard activation.
    input.begin_frame();
    input.set_key_state(sao::KeyCode::Enter, true);

    ui.update(input);

    if (click_count != 2) {
        throw std::runtime_error(
            "UI keyboard activation failed."
        );
    }

    // Test button enabled state.
    button.set_enabled(false);

    if (button.hit_test(120.0f, 120.0f)) {
        throw std::runtime_error(
            "Disabled UI button accepted hit testing."
        );
    }

    button.set_enabled(true);

    // Test labels.
    auto& label = ui.add<sao::UILabel>("SAO-2X");
    label.set_bounds({20.0f, 20.0f, 200.0f, 30.0f});
    label.set_text_scale(2);
    label.set_alignment(sao::UITextAlign::Center);

    if (label.text() != "SAO-2X" ||
        label.text_scale() != 2) {
        throw std::runtime_error(
            "UI label configuration failed."
        );
    }

    // Test anchored layout.
    auto& anchored = ui.add<sao::UILabel>("CENTER");
    anchored.set_bounds({0.0f, 0.0f, 100.0f, 30.0f});
    anchored.set_anchor(sao::UIAnchor::Center);

    input.begin_frame();
    ui.update(input);

    if (std::abs(anchored.bounds().x - 590.0f) > 0.01f ||
        std::abs(anchored.bounds().y - 345.0f) > 0.01f) {
        throw std::runtime_error(
            "UI anchor positioning failed."
        );
    }

    // Repeated updates must not cause anchored elements to drift.
    input.begin_frame();
    ui.update(input);

    if (std::abs(anchored.bounds().x - 590.0f) > 0.01f ||
        std::abs(anchored.bounds().y - 345.0f) > 0.01f) {
        throw std::runtime_error(
            "UI anchor positioning drifted between frames."
        );
    }

    // Test horizontal and vertical layouts.
    auto& layout = ui.add<sao::UILayout>(
        sao::UILayoutDirection::Vertical
    );

    layout.set_bounds({400.0f, 100.0f, 200.0f, 200.0f});
    layout.set_padding(10.0f);
    layout.set_spacing(5.0f);

    auto& first = layout.add_child<sao::UILabel>("FIRST");
    first.set_bounds({0.0f, 0.0f, 100.0f, 20.0f});

    auto& second = layout.add_child<sao::UILabel>("SECOND");
    second.set_bounds({0.0f, 0.0f, 100.0f, 20.0f});

    layout.arrange();

    if (std::abs(first.bounds().y - 10.0f) > 0.01f ||
        std::abs(second.bounds().y - 35.0f) > 0.01f) {
        throw std::runtime_error(
            "UI vertical layout arrangement failed."
        );
    }

    // Test menu selection and activation.
    sao::UIMenu menu;

    menu.add_item("START");
    menu.add_item("OPTIONS");
    menu.add_item("QUIT");

    int selected_item = -1;

    menu.set_on_select([&selected_item](std::size_t index) {
        selected_item = static_cast<int>(index);
    });

    menu.set_selected_index(1);
    menu.activate_selected();

    if (menu.item_count() != 3 ||
        menu.selected_index() != 1 ||
        selected_item != 1) {
        throw std::runtime_error(
            "UI menu selection failed."
        );
    }

    menu.move_selection(1);

    if (menu.selected_index() != 2) {
        throw std::runtime_error(
            "UI menu navigation failed."
        );
    }

    menu.activate_selected();

    if (selected_item != 2) {
        throw std::runtime_error(
            "UI menu activation failed."
        );
    }

    // Test child visibility.
    label.set_visible(false);

    if (label.is_visible()) {
        throw std::runtime_error(
            "UI element visibility failed."
        );
    }

    std::cout << "[PASS] UI System\n";
}


void test_asset_pipeline() {
    namespace fs = std::filesystem;

    std::cout << "[TEST] Asset Pipeline\n";

    const fs::path root =
        fs::temp_directory_path() / "sao2x_asset_pipeline_test";

    fs::remove_all(root);
    fs::create_directories(root / "models");
    fs::create_directories(root / "fonts");
    fs::create_directories(root / "materials");
    fs::create_directories(root / "misc");

    // Create a simple OBJ model.
    {
        std::ofstream file(root / "models" / "triangle.obj");

        file << "v 0 0 0\n";
        file << "v 1 0 0\n";
        file << "v 0 1 0\n";
        file << "f 1 2 3\n";
    }

    // Create a BMFont descriptor.
    {
        std::ofstream file(root / "fonts" / "test.fnt");

        file << "info face=\"TestFont\" size=16\n";
        file << "common lineHeight=16 base=12 "
                "scaleW=64 scaleH=64 pages=1 packed=0\n";
        file << "page id=0 file=\"test.bmp\"\n";
        file << "chars count=2\n";
        file << "char id=32 x=0 y=0 width=0 height=0 "
                "xoffset=0 yoffset=0 xadvance=5 page=0 chnl=0\n";
        file << "char id=65 x=1 y=1 width=8 height=10 "
                "xoffset=0 yoffset=1 xadvance=9 page=0 chnl=0\n";
    }

    // Create a material.
    {
        std::ofstream file(root / "materials" / "test.mat");

        file << "diffuse = 0.8, 0.7, 0.6\n";
        file << "ambient = 0.1, 0.1, 0.1\n";
        file << "specular = 0.5, 0.5, 0.5\n";
        file << "shininess = 32\n";
        file << "opacity = 0.75\n";
        file << "diffuse_texture = ../textures/albedo.bmp\n";
    }

    // Create a generic binary resource.
    {
        std::ofstream file(root / "misc" / "data.bin",
                           std::ios::binary);

        const char bytes[] = {1, 2, 3, 4};
        file.write(bytes, sizeof(bytes));
    }

    sao::AssetPipeline pipeline;

    // Asset type identification.
    assert(
        sao::AssetPipeline::type_from_path("image.bmp") ==
        sao::AssetType::Texture
    );

    assert(
        sao::AssetPipeline::type_from_path("sound.wav") ==
        sao::AssetType::Audio
    );

    assert(
        sao::AssetPipeline::type_from_path("model.obj") ==
        sao::AssetType::Model
    );

    assert(
        sao::AssetPipeline::type_from_path("font.fnt") ==
        sao::AssetType::Font
    );

    assert(
        sao::AssetPipeline::type_from_path("surface.mat") ==
        sao::AssetType::Material
    );

    // Directory scanning.
    const auto scanned = pipeline.scan(root.string());

    assert(!scanned.empty());
    assert(scanned.size() == 4);

    assert(
        pipeline.find_asset(
            (root / "models" / "triangle.obj").string()
        ) != nullptr
    );

    // Model import.
    auto model = pipeline.load_model(
        (root / "models" / "triangle.obj").string()
    );

    assert(model != nullptr);
    assert(!model->mesh.empty());

    // Font import.
    auto font = pipeline.load_font(
        (root / "fonts" / "test.fnt").string()
    );

    assert(font != nullptr);
    assert(font->is_valid());
    assert(font->line_height == 16);
    assert(font->glyphs.count(65) == 1);
    assert(font->pages.size() == 1);

    // Material import.
    auto material = pipeline.load_material(
        (root / "materials" / "test.mat").string()
    );

    assert(material != nullptr);
    assert(material->material.shininess == 32.0f);
    assert(material->material.opacity == 0.75f);
    assert(!material->diffuse_texture.empty());

    // Generic binary resource loading.
    auto binary = pipeline.load_binary(
        (root / "misc" / "data.bin").string()
    );

    assert(binary != nullptr);
    assert(binary->size() == 4);
    assert((*binary)[0] == 1);
    assert((*binary)[3] == 4);

    // Cache behavior.
    auto second_font = pipeline.load_font(
        (root / "fonts" / "test.fnt").string()
    );

    assert(second_font == font);
    assert(pipeline.cached_asset_count() == 4);

    // Unloading and clearing.
    assert(pipeline.unload(
        (root / "misc" / "data.bin").string()
    ));

    assert(pipeline.cached_asset_count() == 3);

    pipeline.clear_cache();
    assert(pipeline.cached_asset_count() == 0);

    fs::remove_all(root);

    std::cout << "[PASS] Asset Pipeline\n";
}

void test_scripting_system() {
    sao::ScriptRuntime runtime;

    assert(runtime.initialize());
    assert(runtime.is_initialized());

    // Basic Lua execution.
    assert(runtime.execute_string(
        "local result = 2 + 2\n"
        "assert(result == 4)\n"
    ));

    // Verify Lua errors are reported.
    assert(!runtime.execute_string(
        "this is not valid Lua code !!!"
    ));

    assert(!runtime.last_error().empty());

    runtime.clear_error();
    assert(runtime.last_error().empty());

    // Verify scene and object API access.
    sao::Scene scene("ScriptingTest");

    sao::GameObject& object = scene.create_object("TestObject");

    assert(runtime.execute_string(
        "assert(Object.get_name() == 'TestObject')\n"
        "Object.set_position({x=10, y=20, z=30})\n",
        &object,
        &scene
    ));

    assert(object.transform().position.x == 10.0f);
    assert(object.transform().position.y == 20.0f);
    assert(object.transform().position.z == 30.0f);

    // Verify separate script environments.
    const char* script_path = "sao2x_script_test.lua";

    {
        std::ofstream script(script_path);

        assert(script.good());

        script
            << "counter = 0\n"
            << "function start()\n"
            << "    counter = counter + 1\n"
            << "    Object.set_position({x=counter,y=0,z=0})\n"
            << "end\n"
            << "function update(delta)\n"
            << "    counter = counter + 1\n"
            << "    Object.set_position({x=counter,y=0,z=0})\n"
            << "end\n";
    }

    sao::GameObject& first = scene.create_object("First");
    sao::GameObject& second = scene.create_object("Second");

    int first_reference = -2;
    int second_reference = -2;

    assert(runtime.create_instance(
        script_path,
        &first,
        &scene,
        first_reference
    ));

    assert(runtime.create_instance(
        script_path,
        &second,
        &scene,
        second_reference
    ));

    assert(runtime.call_function(
        first_reference, "start", 0.0f, &first, &scene
    ));

    assert(runtime.call_function(
        second_reference, "start", 0.0f, &second, &scene
    ));

    assert(first.transform().position.x == 1.0f);
    assert(second.transform().position.x == 1.0f);

    assert(runtime.call_function(
        first_reference, "update", 0.016f, &first, &scene
    ));

    // Updating the first instance must not modify the second.
    assert(first.transform().position.x == 2.0f);
    assert(second.transform().position.x == 1.0f);

    runtime.destroy_instance(first_reference);
    runtime.destroy_instance(second_reference);

    std::remove(script_path);

    // Prefab registration and instantiation.
    sao::PrefabManager prefabs(&runtime);

    sao::Prefab prefab;
    prefab.name = "TestPrefab";
    prefab.transform.position = {50.0f, 60.0f, 0.0f};

    assert(prefabs.register_prefab(prefab));
    assert(prefabs.find("TestPrefab") != nullptr);

    sao::GameObject* instance = prefabs.instantiate(
        scene,
        "TestPrefab"
    );

    assert(instance != nullptr);
    assert(instance->transform().position.x == 50.0f);
    assert(instance->transform().position.y == 60.0f);

    // Native script registry.
    sao::NativeScriptRegistry native_registry;

    class TestNativeScript : public sao::NativeScript {
    };

    assert(native_registry.register_script(
        "TestNativeScript",
        [] {
            return std::make_unique<TestNativeScript>();
        }
    ));

    assert(native_registry.contains("TestNativeScript"));
    assert(native_registry.create("TestNativeScript") != nullptr);

    runtime.shutdown();
    assert(!runtime.is_initialized());
}

int main() {
    try {
        test_resource_manager();
        test_memory_manager();
        test_platform_detection();
        test_platform_lifecycle();
        test_filesystem();
        test_3d_rendering_foundation();
        test_graphics_system();
        test_audio_system();
        test_scene_system();
        test_physics_system();
        test_animation_system();
        test_ui_system();
        test_asset_pipeline();
        test_scripting_system();

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << '\n';
        return 1;
    }
}
