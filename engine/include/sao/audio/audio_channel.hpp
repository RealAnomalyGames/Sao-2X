#pragma once

#include <cstdint>

namespace sao {

class AudioManager;

class AudioChannel {
public:
    AudioChannel() = default;

    bool is_valid() const;
    bool is_playing() const;

    void play();
    void pause();
    void resume();
    void stop();

    void set_volume(float volume);
    void set_pitch(float pitch);
    void set_looping(bool looping);

private:
    friend class AudioManager;

    AudioChannel(AudioManager* manager, std::uint64_t id);

    AudioManager* manager_ = nullptr;
    std::uint64_t id_ = 0;
};

}
