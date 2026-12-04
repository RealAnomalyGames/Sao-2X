#pragma once

#include "sao/rendering/math3d.hpp"

namespace sao {

struct Transform {
    Vector3 position{0.0f, 0.0f, 0.0f};
    Vector3 rotation{0.0f, 0.0f, 0.0f};
    Vector3 scale{1.0f, 1.0f, 1.0f};

    void reset() noexcept {
        position = {0.0f, 0.0f, 0.0f};
        rotation = {0.0f, 0.0f, 0.0f};
        scale = {1.0f, 1.0f, 1.0f};
    }
};

} // namespace sao
