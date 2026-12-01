#pragma once

#include "sao/audio/audio_types.hpp"
#include "sao/audio/audio_clip.hpp"
#include "sao/audio/audio_channel.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

namespace sao {

class AudioManager {
public:
    AudioManager();
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Initializes the audio subsystem.
    // The actual output device is opened only when playback begins.
    bool initialize();
    void shutdown();

    bool is_initialized() const noexcept;
    bool is_device_ready() const noexcept;

    // Audio loading and caching.
    std::shared_ptr<AudioClip> load(
        const std::string& file_path
    );

    void clear_cache();
    std::size_t cached_clip_count() const noexcept;

    // Playback.
    AudioChannel play(
        const std::shared_ptr<AudioClip>& clip,
        AudioBus bus = AudioBus::SoundEffect
    );

    AudioChannel play_music(
        const std::shared_ptr<AudioClip>& clip,
        bool looping = true
    );

    void pause_music();
    void resume_music();
    void stop_music();

    // Volume controls. Values are clamped to [0, 1].
    void set_master_volume(float volume);
    void set_music_volume(float volume);
    void set_sound_effect_volume(float volume);

    float master_volume() const noexcept;
    float music_volume() const noexcept;
    float sound_effect_volume() const noexcept;

private:
    friend class AudioChannel;

    struct Impl;
    std::unique_ptr<Impl> impl_;

    bool ensure_device();

    bool channel_valid(std::uint64_t id) const;
    bool channel_playing(std::uint64_t id) const;

    void channel_play(std::uint64_t id);
    void channel_pause(std::uint64_t id);
    void channel_stop(std::uint64_t id);

    void channel_set_volume(
        std::uint64_t id,
        float volume
    );

    void channel_set_pitch(
        std::uint64_t id,
        float pitch
    );

    void channel_set_looping(
        std::uint64_t id,
        bool looping
    );

    void update_channel_volume(std::uint64_t id);
};

}
