#include "renderer/HudRenderer.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

namespace overloaded::renderer {

namespace {

// Segment bits: 0 top, 1 top right, 2 bottom right, 3 bottom, 4 bottom left, 5 top left, 6 middle.
constexpr std::uint8_t segmentMask[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

constexpr float digitAspect = 0.55f;
constexpr float digitSpacing = 0.22f;

}  // namespace

HudRenderer::HudRenderer() : shader_("shaders/hud.vert", "shaders/hud.frag") {
    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

    const auto stride = static_cast<GLsizei>(sizeof(HudVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(2 * sizeof(float)));
    glBindVertexArray(0);
}

HudRenderer::~HudRenderer() {
    if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
    if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
}

void HudRenderer::begin(int screenWidth, int screenHeight) {
    screenWidth_ = std::max(1, screenWidth);
    screenHeight_ = std::max(1, screenHeight);
    vertices_.clear();
}

void HudRenderer::rect(float x, float y, float width, float height, const glm::vec4& c) {
    const HudVertex a{x, y, c.r, c.g, c.b, c.a};
    const HudVertex b{x + width, y, c.r, c.g, c.b, c.a};
    const HudVertex d{x + width, y + height, c.r, c.g, c.b, c.a};
    const HudVertex e{x, y + height, c.r, c.g, c.b, c.a};
    vertices_.insert(vertices_.end(), {a, b, d, a, d, e});
}

void HudRenderer::digit(int value, float x, float y, float height, const glm::vec4& color) {
    const float w = height * digitAspect;
    const float t = height * 0.14f;
    const float half = height * 0.5f;
    const std::uint8_t mask = segmentMask[std::clamp(value, 0, 9)];

    if (mask & (1 << 0)) rect(x, y, w, t, color);
    if (mask & (1 << 1)) rect(x + w - t, y, t, half, color);
    if (mask & (1 << 2)) rect(x + w - t, y + half, t, half, color);
    if (mask & (1 << 3)) rect(x, y + height - t, w, t, color);
    if (mask & (1 << 4)) rect(x, y + half, t, half, color);
    if (mask & (1 << 5)) rect(x, y, t, half, color);
    if (mask & (1 << 6)) rect(x, y + half - t * 0.5f, w, t, color);
}

float HudRenderer::numberWidth(int value, float digitHeight) const {
    const auto count = static_cast<float>(std::to_string(std::max(0, value)).size());
    const float w = digitHeight * digitAspect;
    return count * w + (count - 1.0f) * digitHeight * digitSpacing;
}

float HudRenderer::number(int value, float x, float y, float digitHeight, const glm::vec4& color) {
    const std::string text = std::to_string(std::max(0, value));
    const float w = digitHeight * digitAspect;
    for (const char ch : text) {
        digit(ch - '0', x, y, digitHeight, color);
        x += w + digitHeight * digitSpacing;
    }
    return x;
}

void HudRenderer::end() {
    if (vertices_.empty()) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    shader_.use();
    shader_.setVec2("uScreen", glm::vec2(static_cast<float>(screenWidth_), static_cast<float>(screenHeight_)));

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices_.size() * sizeof(HudVertex)),
                 vertices_.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices_.size()));
    glBindVertexArray(0);

    glDisable(GL_BLEND);
}

}  // namespace overloaded::renderer
