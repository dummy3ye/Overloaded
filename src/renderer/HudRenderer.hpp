#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "renderer/GlFunctions.hpp"
#include "renderer/Shader.hpp"

namespace overloaded::renderer {

// Batched 2D rectangles in pixel space (origin top left). Numbers are drawn
// as seven segment digits, so no font or texture is needed.
class HudRenderer {
public:
    HudRenderer();
    ~HudRenderer();

    HudRenderer(const HudRenderer&) = delete;
    HudRenderer& operator=(const HudRenderer&) = delete;

    void begin(int screenWidth, int screenHeight);
    void rect(float x, float y, float width, float height, const glm::vec4& color);
    // Returns the x coordinate right after the number.
    float number(int value, float x, float y, float digitHeight, const glm::vec4& color);
    float numberWidth(int value, float digitHeight) const;
    void end();

private:
    struct HudVertex {
        float x, y, r, g, b, a;
    };

    void digit(int value, float x, float y, float height, const glm::vec4& color);

    Shader shader_;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    std::vector<HudVertex> vertices_;
    int screenWidth_ = 1;
    int screenHeight_ = 1;
};

}  // namespace overloaded::renderer
