#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "renderer/GlFunctions.hpp"

namespace overloaded::renderer {

// One printable ASCII glyph, baked into a signed distance field atlas.
struct FontGlyph {
    // Atlas rectangle of the glyph, already widened by the SDF spread so the
    // soft edge survives filtering.
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;

    // Quad corners in reference pixels, relative to the pen at the baseline.
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;

    float advance = 0.0f;
};

// Bakes a TrueType file into a signed distance field atlas once at startup, so
// text stays sharp at any size and can be given a neon halo for free. Metrics
// are reported in reference pixels (the bake size); drawing scales them.
class Font {
  public:
    static constexpr int firstChar = 32;
    static constexpr int lastChar = 126;
    static constexpr int charCount = lastChar - firstChar + 1;
    static constexpr float bakeSize = 72.0f;
    static constexpr float spread = 4.0f;

    Font() = default;
    ~Font();

    Font(const Font &) = delete;
    Font &operator=(const Font &) = delete;

    // Healthier to fail loudly than to draw invisible text: returns false and
    // leaves the font unusable if the file cannot be read or baked.
    bool load(const std::string &assetPath);

    bool valid() const {
        return texture_ != 0;
    }
    GLuint texture() const {
        return texture_;
    }

    const FontGlyph &glyph(char c) const;
    float measure(const std::string &text, float pixelSize) const;
    float ascent(float pixelSize) const;
    float descent(float pixelSize) const;
    float lineHeight(float pixelSize) const;

  private:
    std::array<FontGlyph, charCount> glyphs_{};
    GLuint texture_ = 0;
    float ascent_ = 0.0f;  // reference pixels
    float descent_ = 0.0f; // reference pixels, positive
    float lineGap_ = 0.0f; // reference pixels
};

} // namespace overloaded::renderer
