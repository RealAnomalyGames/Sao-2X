#pragma once

#include "sao/rendering/texture.hpp"
#include "sao/rendering/transform2d.hpp"

namespace sao {

struct Sprite {
    const Texture* texture = nullptr;

    Transform2D transform;

    Color tint = Color::white();

    bool visible = true;
    int layer = 0;

    // Texture-atlas source rectangle.
    // A width or height of zero means use the full texture dimension.
    int source_x = 0;
    int source_y = 0;
    int source_width = 0;
    int source_height = 0;
};

}
