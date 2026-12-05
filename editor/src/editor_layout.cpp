#include "sao_editor/editor_layout.hpp"

#include <algorithm>

namespace sao_editor {

void EditorLayout::calculate(int width, int height) {
    constexpr int left_width = 230;
    constexpr int right_width = 300;
    constexpr int bottom_height = 190;

    constexpr int minimum_viewport_width = 200;

    const int usable_width = std::max(
        0,
        width - left_width - right_width
    );

    const int viewport_width = std::max(
        minimum_viewport_width,
        usable_width
    );

    const int main_height = std::max(
        0,
        height - bottom_height
    );

    hierarchy = {
        0,
        0,
        left_width,
        main_height
    };

    viewport = {
        left_width,
        0,
        viewport_width,
        main_height
    };

    inspector = {
        left_width + viewport_width,
        0,
        right_width,
        main_height
    };

    assets = {
        0,
        main_height,
        width,
        bottom_height
    };
}

}
