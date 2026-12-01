#pragma once

#include <string>

namespace sao {

class AudioManager;

class AudioClip {
public:
    const std::string& path() const noexcept;
    float duration() const noexcept;

private:
    friend class AudioManager;

    AudioClip(std::string path, float duration);

    std::string path_;
    float duration_ = 0.0f;
};

}
