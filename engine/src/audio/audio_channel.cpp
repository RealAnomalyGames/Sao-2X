#include "sao/audio/audio_channel.hpp"
#include "sao/audio/audio_manager.hpp"

namespace sao {

AudioChannel::AudioChannel(
    AudioManager* manager,
    std::uint64_t id
)
    : manager_(manager),
      id_(id) {
}

bool AudioChannel::is_valid() const {
    return manager_ && manager_->channel_valid(id_);
}

bool AudioChannel::is_playing() const {
    return manager_ && manager_->channel_playing(id_);
}

void AudioChannel::play() {
    if (manager_) {
        manager_->channel_play(id_);
    }
}

void AudioChannel::pause() {
    if (manager_) {
        manager_->channel_pause(id_);
    }
}

void AudioChannel::resume() {
    play();
}

void AudioChannel::stop() {
    if (manager_) {
        manager_->channel_stop(id_);
    }
}

void AudioChannel::set_volume(float volume) {
    if (manager_) {
        manager_->channel_set_volume(id_, volume);
    }
}

void AudioChannel::set_pitch(float pitch) {
    if (manager_) {
        manager_->channel_set_pitch(id_, pitch);
    }
}

void AudioChannel::set_looping(bool looping) {
    if (manager_) {
        manager_->channel_set_looping(id_, looping);
    }
}

}
