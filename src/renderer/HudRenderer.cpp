#include "renderer/HudRenderer.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

namespace overloaded::renderer {

namespace {

// Segment bits: 0 top, 1 top right, 2 bottom right, 3 bottom, 4 bottom left, 5 top left, 6 middle.
constexpr std::uint8_t segmentMask[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66,
                                          0x6D, 0x7D, 0x07, 0x7F, 0x6F};

constexpr float digitAspect = 0.55f;
constexpr float digitSpacing = 0.22f;

float textWidth(const Font &font, const std::string &value, float size, float tracking) {
    if (value.empty()) return 0.0f;
    return font.measure(value, size) + tracking * static_cast<float>(value.size() - 1);
}

} // namespace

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
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void *>(2 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void *>(4 * sizeof(float)));
    glBindVertexArray(0);

    // Solid rectangles sample a 1x1 white texel through the same shader.
    const std::uint8_t white = 255;
    glGenTextures(1, &whiteTexture_);
    glBindTexture(GL_TEXTURE_2D, whiteTexture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
}

HudRenderer::~HudRenderer() {
    if (whiteTexture_ != 0) glDeleteTextures(1, &whiteTexture_);
    if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
    if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
}

void HudRenderer::begin(int screenWidth, int screenHeight) {
    screenWidth_ = std::max(1, screenWidth);
    screenHeight_ = std::max(1, screenHeight);
    vertices_.clear();
    runs_.clear();
}

void HudRenderer::useTexture(GLuint texture, float glow) {
    if (!runs_.empty()) {
        DrawRun &current = runs_.back();
        if (current.texture == texture && current.glow == glow) return;
        current.count = vertices_.size() - current.first;
        if (current.count == 0) runs_.pop_back();
    }
    DrawRun run;
    run.first = vertices_.size();
    run.texture = texture;
    run.glow = glow;
    runs_.push_back(run);
}

void HudRenderer::quad(float x, float y, float width, float height, float u0, float v0, float u1,
                       float v1, const glm::vec4 &c) {
    const HudVertex a{x, y, u0, v0, c.r, c.g, c.b, c.a};
    const HudVertex b{x + width, y, u1, v0, c.r, c.g, c.b, c.a};
    const HudVertex d{x + width, y + height, u1, v1, c.r, c.g, c.b, c.a};
    const HudVertex e{x, y + height, u0, v1, c.r, c.g, c.b, c.a};
    vertices_.insert(vertices_.end(), {a, b, d, a, d, e});
}

void HudRenderer::rect(float x, float y, float width, float height, const glm::vec4 &c) {
    useTexture(whiteTexture_, 0.0f);
    quad(x, y, width, height, 0.0f, 0.0f, 1.0f, 1.0f, c);
}

void HudRenderer::text(const Font &font, const std::string &value, float x, float top, float size,
                       const glm::vec4 &color, TextAlign align, float glow, float tracking) {
    if (!font.valid() || value.empty() || size <= 0.0f) return;

    const float width = textWidth(font, value, size, tracking);
    float penX = x;
    if (align == TextAlign::Center) {
        penX -= width * 0.5f;
    } else if (align == TextAlign::Right) {
        penX -= width;
    }

    const float scale = size / Font::bakeSize;
    const float baseline = top + font.ascent(size);

    useTexture(font.texture(), glow);
    for (const char c : value) {
        const FontGlyph &glyph = font.glyph(c);
        const float left = penX + glyph.x0 * scale;
        const float glyphTop = baseline + glyph.y0 * scale;
        const float glyphWidth = (glyph.x1 - glyph.x0) * scale;
        const float glyphHeight = (glyph.y1 - glyph.y0) * scale;
        quad(left, glyphTop, glyphWidth, glyphHeight, glyph.u0, glyph.v0, glyph.u1, glyph.v1,
             color);
        penX += glyph.advance * scale + tracking;
    }
}

void HudRenderer::digit(int value, float x, float y, float height, const glm::vec4 &color) {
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

float HudRenderer::number(int value, float x, float y, float digitHeight, const glm::vec4 &color) {
    const std::string text = std::to_string(std::max(0, value));
    const float w = digitHeight * digitAspect;
    for (const char ch : text) {
        digit(ch - '0', x, y, digitHeight, color);
        x += w + digitHeight * digitSpacing;
    }
    return x;
}

void HudRenderer::draw(const UiFrame &frame, const Font &body, const Font &bold) {
    for (const UiRect &item : frame.rects) {
        rect(item.x, item.y, item.width, item.height, item.color);
    }
    for (const UiText &item : frame.texts) {
        const Font &font = item.bold ? bold : body;
        if (!font.valid()) continue;

        if (item.underline) {
            const float width = textWidth(font, item.text, item.size, item.tracking);
            float left = item.x;
            if (item.align == TextAlign::Center) {
                left -= width * 0.5f;
            } else if (item.align == TextAlign::Right) {
                left -= width;
            }
            const float thickness = std::max(1.5f, item.size * 0.065f);
            useTexture(whiteTexture_, 0.0f);
            quad(left, item.y + item.size * 1.24f, width, thickness, 0.0f, 0.0f, 1.0f, 1.0f,
                 glm::vec4(glm::vec3(item.color), item.color.a * 0.85f));
        }

        text(font, item.text, item.x, item.y, item.size, item.color, item.align, item.glow,
             item.tracking);
    }
}

void HudRenderer::end() {
    if (!runs_.empty()) {
        runs_.back().count = vertices_.size() - runs_.back().first;
        if (runs_.back().count == 0) runs_.pop_back();
    }
    if (runs_.empty()) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    shader_.use();
    shader_.setVec2("uScreen",
                    glm::vec2(static_cast<float>(screenWidth_), static_cast<float>(screenHeight_)));
    shader_.setInt("uAtlas", 0);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices_.size() * sizeof(HudVertex)),
                 vertices_.data(), GL_DYNAMIC_DRAW);

    glActiveTexture(GL_TEXTURE0);
    for (const DrawRun &run : runs_) {
        glBindTexture(GL_TEXTURE_2D, run.texture);
        shader_.setFloat("uGlow", run.glow);
        glDrawArrays(GL_TRIANGLES, static_cast<GLint>(run.first), static_cast<GLsizei>(run.count));
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_BLEND);
}

} // namespace overloaded::renderer
