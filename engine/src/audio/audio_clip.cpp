#include "sao/audio/audio_clip.hpp"

#include <utility>

namespace sao {

AudioClip::AudioClip(std::string path, float duration)
    : path_(std::move(path)),
      duration_(duration) {
}

const std::string& AudioClip::path() const noexcept {
    return path_;
}

float AudioClip::duration() const noexcept {
    return duration_;
}

}
