#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "renderer/Font.hpp"
#include "renderer/GlFunctions.hpp"
#include "renderer/Shader.hpp"
#include "renderer/UiFrame.hpp"

namespace overloaded::renderer {

// Batched 2D overlay in pixel space (origin top left). Solid rectangles and
// distance field text share one shader and one buffer; texture changes split
// the batch into runs. In-run 7 segment digits are kept for the flight HUD,
// menus use the font so they read like real UI.
class HudRenderer {
  public:
    HudRenderer();
    ~HudRenderer();

    HudRenderer(const HudRenderer &) = delete;
    HudRenderer &operator=(const HudRenderer &) = delete;

    void begin(int screenWidth, int screenHeight);
    void rect(float x, float y, float width, float height, const glm::vec4 &color);

    // x is the left edge of the text box; top is the top of the line. Alignment
    // moves the box around x, so centred text only needs the centre point.
    void text(const Font &font, const std::string &value, float x, float top, float size,
              const glm::vec4 &color, TextAlign align = TextAlign::Left, float glow = 0.0f,
              float tracking = 0.0f);

    // Returns the x coordinate right after the number.
    float number(int value, float x, float y, float digitHeight, const glm::vec4 &color);
    float numberWidth(int value, float digitHeight) const;

    void draw(const UiFrame &frame, const Font &body, const Font &bold);
    void end();

  private:
    struct HudVertex {
        float x, y;
        float u, v;
        float r, g, b, a;
    };

    struct DrawRun {
        std::size_t first = 0;
        std::size_t count = 0;
        GLuint texture = 0;
        float glow = 0.0f;
    };

    void quad(float x, float y, float width, float height, float u0, float v0, float u1, float v1,
              const glm::vec4 &color);
    void useTexture(GLuint texture, float glow);
    void digit(int value, float x, float y, float height, const glm::vec4 &color);

    Shader shader_;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint whiteTexture_ = 0;
    std::vector<HudVertex> vertices_;
    std::vector<DrawRun> runs_;
    int screenWidth_ = 1;
    int screenHeight_ = 1;
};

} // namespace overloaded::renderer
