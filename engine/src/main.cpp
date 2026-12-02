
#include <iostream>
#include <memory>
#include <string>
#include <exception>

#include "sao/application.hpp"
#include "sao/input/input_manager.hpp"
#include "sao/audio/audio_manager.hpp"

#include "sao/rendering/renderer3d.hpp"
#include "sao/rendering/mesh.hpp"
#include "sao/rendering/material.hpp"
#include "sao/rendering/camera3d.hpp"
#include "sao/rendering/light.hpp"
#include "sao/rendering/math3d.hpp"

#ifdef _WIN32
#include "sao/platform/windows/window_win32.hpp"
#include "sao/rendering/opengl_renderer3d.hpp"
#endif

#ifndef SAO2X_ASSET_DIR
#define SAO2X_ASSET_DIR "assets"
#endif

static std::string audio_asset_path(const char* filename) {
    return std::string(SAO2X_ASSET_DIR) +
        "/audio/" + filename;
}

class Sao2XDemo final : public sao::Application {
public:
    void onInitialize() override {
        engine().logger().info(
            "Initializing Sao-2X demonstration."
        );

        window_ = engine().platform().create_window();

        if (!window_) {
            engine().logger().error(
                "Failed to create the application window."
            );

            requestStop();
            return;
        }

        load_audio_demo();

        window_->set_input_manager(&engine().input());

        configure_input();

        camera_.position = {0.0f, 0.0f, 5.0f};
        camera_.target = {0.0f, 0.0f, 0.0f};
        camera_.up = {0.0f, 1.0f, 0.0f};
        camera_.field_of_view = 60.0f;
        camera_.near_plane = 0.1f;
        camera_.far_plane = 100.0f;

        cube_ = sao::Mesh::create_cube();

        cube_transform_.position = {0.0f, 0.0f, 0.0f};
        cube_transform_.rotation = {0.0f, 0.0f, 0.0f};
        cube_transform_.scale = {1.5f, 1.5f, 1.5f};

        material_.diffuse = {0.2f, 0.55f, 0.95f};
        material_.ambient = {0.15f, 0.15f, 0.15f};
        material_.specular = {1.0f, 1.0f, 1.0f};
        material_.shininess = 32.0f;
        material_.opacity = 1.0f;

        const sao::Light3D light =
            sao::Light3D::directional(
                {-0.5f, -1.0f, -0.5f},
                {1.0f, 1.0f, 1.0f},
                1.0f
            );

        bool gpu_initialized = false;

#ifdef _WIN32
        auto* native_window =
            dynamic_cast<sao::Win32Window*>(window_.get());

        if (native_window) {
            gpu_renderer_ =
                std::make_unique<sao::OpenGLRenderer3D>(
                    *native_window
                );

            if (gpu_renderer_->initialize()) {
                gpu_renderer_->add_light(light);
                gpu_initialized = true;

                engine().logger().info(
                    "OpenGL renderer initialized successfully."
                );

                engine().logger().info(
                    std::string("OpenGL version: ") +
                    gpu_renderer_->graphics_version()
                );

                engine().logger().info(
                    std::string("GPU: ") +
                    gpu_renderer_->graphics_renderer()
                );
            } else {
                engine().logger().warning(
                    std::string("OpenGL initialization failed: ") +
                    gpu_renderer_->last_error()
                );

                gpu_renderer_.reset();
            }
        }
#endif

        if (!gpu_initialized) {
            renderer_ =
                std::make_unique<sao::Renderer3D>(*window_);

            renderer_->add_light(light);

            engine().logger().info(
                "Using the software 3D renderer."
            );
        }

        engine().logger().info(
            "Sao-2X demonstration initialized."
        );

        print_controls();
    }

    void onUpdate(float delta_time) override {
        if (!window_) {
            requestStop();
            return;
        }

        window_->poll_events();

        if (!window_->is_open()) {
            requestStop();
            return;
        }

        auto& input = engine().input();

        // Keyboard input

        if (input.key_down(sao::KeyCode::W)) {
            cube_transform_.rotation.x -= delta_time;
        }

        if (input.key_down(sao::KeyCode::S)) {
            cube_transform_.rotation.x += delta_time;
        }

        if (input.key_down(sao::KeyCode::A)) {
            cube_transform_.rotation.y -= delta_time;
        }

        if (input.key_down(sao::KeyCode::D)) {
            cube_transform_.rotation.y += delta_time;
        }

        if (input.key_pressed(sao::KeyCode::Space)) {
            reset_cube();

            engine().logger().info(
                "Keyboard: Space pressed. Cube reset."
            );
        }

        if (input.key_pressed(sao::KeyCode::Escape)) {
            requestStop();
        }

        // Audio input

        if (input.key_pressed(sao::KeyCode::M)) {
            if (!music_clip_) {
                engine().logger().warning(
                    "Music cannot play: music.wav was not loaded."
                );
            } else {
                try {
                    if (music_channel_.is_playing()) {
                        engine().audio().pause_music();

                        engine().logger().info(
                            "Music pause requested."
                        );
                    } else if (music_channel_.is_valid()) {
                        engine().audio().resume_music();

                        engine().logger().info(
                            "Music resume requested."
                        );
                    } else {
                        music_channel_ =
                            engine().audio().play_music(
                                music_clip_,
                                true
                            );

                        engine().logger().info(
                            "Music playback requested."
                        );
                    }

                    engine().logger().info(
                        std::string("Audio device ready: ") +
                        (engine().audio().is_device_ready()
                            ? "yes"
                            : "no")
                    );
                }
                catch (const std::exception& error) {
                    engine().logger().error(
                        std::string("Music playback failed: ") +
                        error.what()
                    );
                }
            }
        }

        if (input.key_pressed(sao::KeyCode::F)) {
            if (!effect_clip_) {
                engine().logger().warning(
                    "Sound effect cannot play: effect.wav was not loaded."
                );
            } else {
                try {
                    effect_channel_ = engine().audio().play(
                        effect_clip_,
                        sao::AudioBus::SoundEffect
                    );

                    engine().logger().info(
                        "Sound-effect playback requested."
                    );

                    engine().logger().info(
                        std::string("Audio device ready: ") +
                        (engine().audio().is_device_ready()
                            ? "yes"
                            : "no")
                    );
                }
                catch (const std::exception& error) {
                    engine().logger().error(
                        std::string("Sound-effect playback failed: ") +
                        error.what()
                    );
                }
            }
        }

        if (input.key_pressed(sao::KeyCode::X)) {
            engine().audio().stop_music();

            engine().logger().info(
                "Music stop requested."
            );
        }

        // Input mapping

        if (input.is_action_pressed("MoveLeft")) {
            cube_transform_.position.x -= delta_time * 2.0f;
        }

        if (input.is_action_pressed("MoveRight")) {
            cube_transform_.position.x += delta_time * 2.0f;
        }

        if (input.is_action_pressed("MoveUp")) {
            cube_transform_.position.y += delta_time * 2.0f;
        }

        if (input.is_action_pressed("MoveDown")) {
            cube_transform_.position.y -= delta_time * 2.0f;
        }

        // Mouse input

        if (input.mouse_button_pressed(sao::MouseButton::Left)) {
            change_cube_color();

            engine().logger().info(
                "Mouse: Left button pressed. Cube color changed."
            );
        }

        if (input.mouse_button_pressed(sao::MouseButton::Right)) {
            reset_cube();

            engine().logger().info(
                "Mouse: Right button pressed. Cube reset."
            );
        }

        // Touchscreen input

        const auto touch_count = input.touch_count();

        if (touch_count > 0 && !touch_detected_last_frame_) {
            engine().logger().info(
                "Touchscreen: Touch input detected."
            );
        }

        if (touch_count == 0 && touch_detected_last_frame_) {
            engine().logger().info(
                "Touchscreen: All touches released."
            );
        }

        touch_detected_last_frame_ = touch_count > 0;

        // Controller input

        if (input.controller_connected(0)) {
            if (!controller_detected_last_frame_) {
                engine().logger().info(
                    "Controller: Controller connected."
                );
            }

            if (input.controller_button_down(
                    0,
                    sao::ControllerButton::A
                )) {
                change_cube_color();

                engine().logger().info(
                    "Controller: A button pressed."
                );
            }

            if (input.controller_button_down(
                    0,
                    sao::ControllerButton::B
                )) {
                reset_cube();
            }

            controller_detected_last_frame_ = true;
        } else {
            if (controller_detected_last_frame_) {
                engine().logger().info(
                    "Controller: Controller disconnected."
                );
            }

            controller_detected_last_frame_ = false;
        }

        // Rendering

        const sao::Color3 clear_color{
            0.08f,
            0.09f,
            0.14f
        };

#ifdef _WIN32
        if (gpu_renderer_) {
            gpu_renderer_->begin_frame(
                camera_,
                clear_color
            );

            gpu_renderer_->draw_mesh(
                cube_,
                cube_transform_,
                material_
            );

            gpu_renderer_->end_frame();
            return;
        }
#endif

        if (renderer_) {
            renderer_->begin_frame(
                camera_,
                clear_color
            );

            renderer_->draw_mesh(
                cube_,
                cube_transform_,
                material_
            );

            renderer_->end_frame();
        }
    }

    void onShutdown() override {
#ifdef _WIN32
        gpu_renderer_.reset();
#endif

        renderer_.reset();
        window_.reset();

        engine().logger().info(
            "Sao-2X demonstration stopped."
        );
    }

private:
    void load_audio_demo() {
        engine().logger().info(
            "Loading audio demonstration files."
        );

        try {
            music_clip_ = engine().audio().load(
                audio_asset_path("music.wav")
            );

            engine().logger().info(
                "Music file loaded successfully."
            );
        }
        catch (const std::exception& error) {
            engine().logger().error(
                std::string("Music file loading failed: ") +
                error.what()
            );
        }

        try {
            effect_clip_ = engine().audio().load(
                audio_asset_path("effect.wav")
            );

            engine().logger().info(
                "Sound-effect file loaded successfully."
            );
        }
        catch (const std::exception& error) {
            engine().logger().error(
                std::string("Sound-effect file loading failed: ") +
                error.what()
            );
        }

        engine().logger().info(
            std::string("Music loaded: ") +
            (music_clip_ ? "yes" : "no")
        );

        engine().logger().info(
            std::string("Sound effect loaded: ") +
            (effect_clip_ ? "yes" : "no")
        );

        engine().logger().info(
            "Audio device will initialize when playback is requested."
        );
    }

    void configure_input() {
        auto& input = engine().input();

        input.bind_axis_keys(
            "MoveHorizontal",
            sao::KeyCode::Left,
            sao::KeyCode::Right
        );

        input.bind_axis_keys(
            "MoveVertical",
            sao::KeyCode::Down,
            sao::KeyCode::Up
        );

        input.bind_key("MoveLeft", sao::KeyCode::Left);
        input.bind_key("MoveRight", sao::KeyCode::Right);
        input.bind_key("MoveUp", sao::KeyCode::Up);
        input.bind_key("MoveDown", sao::KeyCode::Down);
    }

    void reset_cube() {
        cube_transform_.position = {0.0f, 0.0f, 0.0f};
        cube_transform_.rotation = {0.0f, 0.0f, 0.0f};
    }

    void change_cube_color() {
        color_index_ = (color_index_ + 1) % 4;

        switch (color_index_) {
            case 0:
                material_.diffuse = {0.2f, 0.55f, 0.95f};
                break;

            case 1:
                material_.diffuse = {0.95f, 0.25f, 0.2f};
                break;

            case 2:
                material_.diffuse = {0.2f, 0.9f, 0.35f};
                break;

            case 3:
                material_.diffuse = {0.9f, 0.75f, 0.15f};
                break;
        }
    }

    void print_controls() {
        std::cout
            << "\n"
            << "========================================\n"
            << "          SAO-2X ENGINE TEST\n"
            << "========================================\n"
            << "\n"
            << "KEYBOARD\n"
            << "  W / A / S / D  Rotate cube\n"
            << "  Arrow keys     Move cube\n"
            << "  Space          Reset cube\n"
            << "  Escape         Exit demo\n"
            << "\n"
            << "MOUSE\n"
            << "  Left click     Change cube color\n"
            << "  Right click    Reset cube\n"
            << "\n"
            << "CONTROLLER\n"
            << "  D-Pad          Move cube\n"
            << "  A              Change cube color\n"
            << "  B              Reset cube\n"
            << "\n"
            << "TOUCHSCREEN\n"
            << "  Touch screen   Detect touch activity\n"
            << "\n"
            << "AUDIO\n"
            << "  M              Play / pause music\n"
            << "  F              Play sound effect\n"
            << "  X              Stop music\n"
            << "\n"
            << "========================================\n"
            << std::endl;
    }

    std::unique_ptr<sao::Window> window_;
    std::unique_ptr<sao::Renderer3D> renderer_;

    std::shared_ptr<sao::AudioClip> music_clip_;
    std::shared_ptr<sao::AudioClip> effect_clip_;

    sao::AudioChannel music_channel_;
    sao::AudioChannel effect_channel_;

#ifdef _WIN32
    std::unique_ptr<sao::OpenGLRenderer3D> gpu_renderer_;
#endif

    sao::Camera3D camera_;
    sao::Mesh cube_;
    sao::Transform3D cube_transform_;
    sao::Material material_;

    int color_index_ = 0;

    bool touch_detected_last_frame_ = false;
    bool controller_detected_last_frame_ = false;
};

int main() {
    Sao2XDemo application;

    sao::EngineConfig config;

    config.application_name = "Sao-2X Audio System Test";
    config.log_level = sao::LogLevel::Debug;
    config.enable_console_logging = true;
    config.enable_file_logging = false;
    config.target_fps = 60;

    return application.run(config);
}
