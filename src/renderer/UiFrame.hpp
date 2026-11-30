#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace overloaded::renderer {

enum class TextAlign { Left, Center, Right };

struct UiRect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    glm::vec4 color{1.0f};
};

struct UiText {
    std::string text;
    float x = 0.0f;
    float y = 0.0f;  // top of the line box, not the baseline
    float size = 16.0f;
    glm::vec4 color{1.0f};
    TextAlign align = TextAlign::Left;
    bool bold = false;
    float glow = 0.0f;       // 0..1 neon halo around the glyphs
    float tracking = 0.0f;   // extra pixels between glyphs
    bool underline = false;  // draws a bar exactly under the measured text
};

// A frame of 2D overlay commands in framebuffer pixels, origin top left.
// The application lays screens out here; the renderer owns fonts, alignment
// and the actual drawing, so core never needs GL or font metrics.
struct UiFrame {
    std::vector<UiRect> rects;
    std::vector<UiText> texts;
};

}  // namespace overloaded::renderer
