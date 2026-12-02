
#include "sao/audio/audio_manager.hpp"

#include <miniaudio.h>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sao {

namespace {

float clamp_volume(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

void report_audio_result(const char* operation, ma_result result) {
    std::cerr
        << "[Sao-2X Audio] "
        << operation
        << ": "
        << (result == MA_SUCCESS ? "SUCCESS" : "FAILED")
        << " (code "
        << static_cast<int>(result)
        << ": "
        << ma_result_description(result)
        << ")"
        << std::endl;
}

}

struct AudioManager::Impl {
    struct ChannelData {
        std::unique_ptr<ma_sound> sound;
        std::shared_ptr<AudioClip> clip;

        AudioBus bus = AudioBus::SoundEffect;

        float volume = 1.0f;
        float pitch = 1.0f;

        bool looping = false;
    };

    bool initialized = false;
    bool device_ready = false;

    ma_engine engine{};

    AudioConfig config;

    std::uint64_t next_channel_id = 1;
    std::uint64_t music_channel_id = 0;

    std::unordered_map<
        std::string,
        std::weak_ptr<AudioClip>
    > clips;

    std::unordered_map<
        std::uint64_t,
        ChannelData
    > channels;
};

AudioManager::AudioManager()
    : impl_(std::make_unique<Impl>()) {
}

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::initialize() {
    if (impl_->initialized) {
        std::cerr
            << "[Sao-2X Audio] Audio manager already initialized."
            << std::endl;
        return true;
    }

    impl_->initialized = true;

    std::cerr
        << "[Sao-2X Audio] Audio manager initialized."
        << std::endl;

    std::cerr
        << "[Sao-2X Audio] Output device initialization is deferred "
        << "until the first playback request."
        << std::endl;

    return true;
}

void AudioManager::shutdown() {
    if (!impl_ || !impl_->initialized) {
        return;
    }

    std::cerr
        << "[Sao-2X Audio] Shutting down audio manager."
        << std::endl;

    for (auto& entry : impl_->channels) {
        if (entry.second.sound) {
            ma_sound_uninit(entry.second.sound.get());
        }
    }

    impl_->channels.clear();
    impl_->music_channel_id = 0;

    if (impl_->device_ready) {
        ma_engine_uninit(&impl_->engine);
        impl_->device_ready = false;

        std::cerr
            << "[Sao-2X Audio] Audio device shut down."
            << std::endl;
    }

    impl_->clips.clear();
    impl_->initialized = false;
}

bool AudioManager::is_initialized() const noexcept {
    return impl_->initialized;
}

bool AudioManager::is_device_ready() const noexcept {
    return impl_->device_ready;
}

bool AudioManager::ensure_device() {
    if (impl_->device_ready) {
        return true;
    }

    if (!impl_->initialized) {
        std::cerr
            << "[Sao-2X Audio] ERROR: Cannot initialize output device. "
            << "Audio manager is not initialized."
            << std::endl;
        return false;
    }

    std::cerr
        << "[Sao-2X Audio] Initializing default playback device..."
        << std::endl;

    const ma_result result =
        ma_engine_init(nullptr, &impl_->engine);

    report_audio_result("Audio device initialization", result);

    if (result != MA_SUCCESS) {
        std::cerr
            << "[Sao-2X Audio] ERROR: Audio playback is unavailable."
            << " Check the Windows playback device and audio settings."
            << std::endl;
        return false;
    }

    impl_->device_ready = true;

    ma_engine_set_volume(
        &impl_->engine,
        impl_->config.master_volume
    );

    std::cerr
        << "[Sao-2X Audio] Audio device is ready."
        << std::endl;

    return true;
}

std::shared_ptr<AudioClip> AudioManager::load(
    const std::string& file_path
) {
    if (!impl_->initialized) {
        throw std::runtime_error(
            "AudioManager has not been initialized."
        );
    }

    if (file_path.empty()) {
        throw std::runtime_error(
            "Audio file path cannot be empty."
        );
    }

    const std::filesystem::path absolute_path =
        std::filesystem::absolute(file_path).lexically_normal();

    const std::string key = absolute_path.string();

    std::cerr
        << "[Sao-2X Audio] Loading audio file: "
        << key
        << std::endl;

    auto cached = impl_->clips.find(key);

    if (cached != impl_->clips.end()) {
        if (auto existing = cached->second.lock()) {
            std::cerr
                << "[Sao-2X Audio] Using cached audio clip: "
                << key
                << std::endl;
            return existing;
        }
    }

    ma_decoder decoder{};

    const ma_result result = ma_decoder_init_file(
        key.c_str(),
        nullptr,
        &decoder
    );

    if (result != MA_SUCCESS) {
        report_audio_result("WAV/audio file decoding", result);

        std::cerr
            << "[Sao-2X Audio] ERROR: Could not decode file: "
            << key
            << std::endl;

        throw std::runtime_error(
            "Could not load audio file: " + key
        );
    }

    ma_uint64 frames = 0;
    ma_format format = ma_format_unknown;
    ma_uint32 channels = 0;
    ma_uint32 sample_rate = 0;

    const ma_result length_result =
        ma_decoder_get_length_in_pcm_frames(
            &decoder,
            &frames
        );

    const ma_result format_result =
        ma_decoder_get_data_format(
            &decoder,
            &format,
            &channels,
            &sample_rate,
            nullptr,
            0
        );

    float duration = 0.0f;

    if (length_result == MA_SUCCESS &&
        format_result == MA_SUCCESS &&
        sample_rate > 0) {
        duration =
            static_cast<float>(frames) /
            static_cast<float>(sample_rate);
    } else {
        report_audio_result("Reading audio duration", length_result);
        report_audio_result("Reading audio format", format_result);
    }

    ma_decoder_uninit(&decoder);

    auto clip = std::shared_ptr<AudioClip>(
        new AudioClip(key, duration)
    );

    impl_->clips[key] = clip;

    std::cerr
        << "[Sao-2X Audio] Successfully loaded: "
        << key
        << std::endl
        << "[Sao-2X Audio] Duration: "
        << duration
        << " seconds"
        << std::endl
        << "[Sao-2X Audio] Channels: "
        << channels
        << ", sample rate: "
        << sample_rate
        << " Hz"
        << std::endl;

    return clip;
}

void AudioManager::clear_cache() {
    impl_->clips.clear();

    std::cerr
        << "[Sao-2X Audio] Audio clip cache cleared."
        << std::endl;
}

std::size_t AudioManager::cached_clip_count() const noexcept {
    std::size_t count = 0;

    for (const auto& entry : impl_->clips) {
        if (!entry.second.expired()) {
            ++count;
        }
    }

    return count;
}

AudioChannel AudioManager::play(
    const std::shared_ptr<AudioClip>& clip,
    AudioBus bus
) {
    if (!clip) {
        throw std::runtime_error(
            "Cannot play an empty audio clip."
        );
    }

    std::cerr
        << "[Sao-2X Audio] Playback requested: "
        << clip->path()
        << " ("
        << (bus == AudioBus::Music ? "Music" : "Sound Effect")
        << ")"
        << std::endl;

    if (!ensure_device()) {
        throw std::runtime_error(
            "Could not initialize the audio output device."
        );
    }

    const std::uint32_t flags =
        MA_SOUND_FLAG_NO_SPATIALIZATION |
        (bus == AudioBus::Music ? MA_SOUND_FLAG_STREAM : 0);

    auto sound = std::make_unique<ma_sound>();

    const ma_result result = ma_sound_init_from_file(
        &impl_->engine,
        clip->path().c_str(),
        flags,
        nullptr,
        nullptr,
        sound.get()
    );

    report_audio_result("Audio playback initialization", result);

    if (result != MA_SUCCESS) {
        throw std::runtime_error(
            "Could not initialize audio playback: " +
            clip->path()
        );
    }

    const std::uint64_t id =
        impl_->next_channel_id++;

    Impl::ChannelData data;

    data.sound = std::move(sound);
    data.clip = clip;
    data.bus = bus;

    ma_sound_set_volume(
        data.sound.get(),
        bus == AudioBus::Music
            ? impl_->config.music_volume
            : impl_->config.sound_effect_volume
    );

    impl_->channels.emplace(id, std::move(data));

    channel_play(id);

    std::cerr
        << "[Sao-2X Audio] Playback channel created. ID: "
        << id
        << std::endl;

    return AudioChannel(this, id);
}

AudioChannel AudioManager::play_music(
    const std::shared_ptr<AudioClip>& clip,
    bool looping
) {
    stop_music();

    AudioChannel channel = play(
        clip,
        AudioBus::Music
    );

    channel.set_looping(looping);

    impl_->music_channel_id =
        impl_->next_channel_id - 1;

    std::cerr
        << "[Sao-2X Audio] Music playback configured. Looping: "
        << (looping ? "yes" : "no")
        << std::endl;

    return channel;
}

void AudioManager::pause_music() {
    if (impl_->music_channel_id != 0) {
        std::cerr
            << "[Sao-2X Audio] Music pause requested."
            << std::endl;

        channel_pause(impl_->music_channel_id);
    }
}

void AudioManager::resume_music() {
    if (impl_->music_channel_id != 0) {
        std::cerr
            << "[Sao-2X Audio] Music resume requested."
            << std::endl;

        channel_play(impl_->music_channel_id);
    }
}

void AudioManager::stop_music() {
    if (impl_->music_channel_id != 0) {
        std::cerr
            << "[Sao-2X Audio] Music stop requested."
            << std::endl;

        channel_stop(impl_->music_channel_id);
        impl_->music_channel_id = 0;
    }
}

void AudioManager::set_master_volume(float volume) {
    impl_->config.master_volume = clamp_volume(volume);

    if (impl_->device_ready) {
        ma_engine_set_volume(
            &impl_->engine,
            impl_->config.master_volume
        );
    }

    std::cerr
        << "[Sao-2X Audio] Master volume: "
        << impl_->config.master_volume
        << std::endl;
}

void AudioManager::set_music_volume(float volume) {
    impl_->config.music_volume = clamp_volume(volume);

    for (const auto& entry : impl_->channels) {
        if (entry.second.bus == AudioBus::Music) {
            update_channel_volume(entry.first);
        }
    }

    std::cerr
        << "[Sao-2X Audio] Music volume: "
        << impl_->config.music_volume
        << std::endl;
}

void AudioManager::set_sound_effect_volume(float volume) {
    impl_->config.sound_effect_volume = clamp_volume(volume);

    for (const auto& entry : impl_->channels) {
        if (entry.second.bus == AudioBus::SoundEffect) {
            update_channel_volume(entry.first);
        }
    }

    std::cerr
        << "[Sao-2X Audio] Sound-effect volume: "
        << impl_->config.sound_effect_volume
        << std::endl;
}

float AudioManager::master_volume() const noexcept {
    return impl_->config.master_volume;
}

float AudioManager::music_volume() const noexcept {
    return impl_->config.music_volume;
}

float AudioManager::sound_effect_volume() const noexcept {
    return impl_->config.sound_effect_volume;
}

void AudioManager::update_channel_volume(std::uint64_t id) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end() || !it->second.sound) {
        return;
    }

    const float bus_volume =
        it->second.bus == AudioBus::Music
            ? impl_->config.music_volume
            : impl_->config.sound_effect_volume;

    ma_sound_set_volume(
        it->second.sound.get(),
        bus_volume * it->second.volume
    );
}

bool AudioManager::channel_valid(std::uint64_t id) const {
    return impl_->channels.find(id) != impl_->channels.end();
}

bool AudioManager::channel_playing(std::uint64_t id) const {
    auto it = impl_->channels.find(id);

    return it != impl_->channels.end() &&
           it->second.sound &&
           ma_sound_is_playing(it->second.sound.get());
}

void AudioManager::channel_play(std::uint64_t id) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end() || !it->second.sound) {
        std::cerr
            << "[Sao-2X Audio] ERROR: Cannot start playback. "
            << "Channel "
            << id
            << " does not exist."
            << std::endl;
        return;
    }

    const ma_result result =
        ma_sound_start(it->second.sound.get());

    report_audio_result("Starting audio playback", result);
}

void AudioManager::channel_pause(std::uint64_t id) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end() || !it->second.sound) {
        return;
    }

    const ma_result result =
        ma_sound_stop(it->second.sound.get());

    report_audio_result("Stopping audio for pause request", result);
}

void AudioManager::channel_stop(std::uint64_t id) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end() || !it->second.sound) {
        return;
    }

    const ma_result stop_result =
        ma_sound_stop(it->second.sound.get());

    report_audio_result("Stopping audio playback", stop_result);

    const ma_result seek_result =
        ma_sound_seek_to_pcm_frame(it->second.sound.get(), 0);

    report_audio_result("Rewinding audio playback", seek_result);
}

void AudioManager::channel_set_volume(
    std::uint64_t id,
    float volume
) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end()) {
        return;
    }

    it->second.volume = clamp_volume(volume);
    update_channel_volume(id);
}

void AudioManager::channel_set_pitch(
    std::uint64_t id,
    float pitch
) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end() || !it->second.sound) {
        return;
    }

    if (pitch <= 0.0f) {
        return;
    }

    it->second.pitch = pitch;

    ma_sound_set_pitch(
        it->second.sound.get(),
        pitch
    );
}

void AudioManager::channel_set_looping(
    std::uint64_t id,
    bool looping
) {
    auto it = impl_->channels.find(id);

    if (it == impl_->channels.end() || !it->second.sound) {
        return;
    }

    it->second.looping = looping;

    ma_sound_set_looping(
        it->second.sound.get(),
        looping ? MA_TRUE : MA_FALSE
    );
}

}
