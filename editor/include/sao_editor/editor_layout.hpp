#pragma once

namespace sao_editor {

struct EditorRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

struct EditorLayout {
    EditorRect hierarchy;
    EditorRect viewport;
    EditorRect inspector;
    EditorRect assets;

    void calculate(int width, int height);
};

}
