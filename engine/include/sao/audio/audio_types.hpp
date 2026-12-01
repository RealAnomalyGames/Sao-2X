#pragma once

namespace sao {

enum class AudioBus {
    Music,
    SoundEffect
};

struct AudioConfig {
    float master_volume = 1.0f;
    float music_volume = 1.0f;
    float sound_effect_volume = 1.0f;
};

}
