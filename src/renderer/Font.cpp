#include "renderer/Font.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

#include "utils/FileUtils.hpp"
#include "utils/Logger.hpp"

namespace overloaded::renderer {

namespace {

constexpr int atlasWidth = 2048;
constexpr int atlasHeight = 1024;
constexpr int atlasPadding = 8;

// Felzenszwalb and Huttenlocher's exact squared Euclidean distance transform,
// run in place on a greyscale grid. O(width * height) per axis pass.
void distanceTransform1D(const float *source, int count, float *target, int *rowStart,
                         float *boundaries) {
    constexpr float big = std::numeric_limits<float>::max();
    int k = 0;
    rowStart[0] = 0;
    boundaries[0] = -big;
    boundaries[1] = big;

    for (int q = 1; q < count; ++q) {
        auto intersection = [&](int index) {
            const float numerator =
                (source[q] + static_cast<float>(q * q)) -
                (source[rowStart[index]] + static_cast<float>(rowStart[index] * rowStart[index]));
            const float denominator = 2.0f * static_cast<float>(q - rowStart[index]);
            return numerator / denominator;
        };
        float s = intersection(k);
        while (s <= boundaries[k]) {
            --k;
            s = intersection(k);
        }
        ++k;
        rowStart[k] = q;
        boundaries[k] = s;
        boundaries[k + 1] = big;
    }

    k = 0;
    for (int q = 0; q < count; ++q) {
        while (boundaries[k + 1] < static_cast<float>(q))
            ++k;
        const float delta = static_cast<float>(q - rowStart[k]);
        target[q] = delta * delta + source[rowStart[k]];
    }
}

void distanceTransform2D(std::vector<float> &grid, int width, int height) {
    const int longest = std::max(width, height);
    std::vector<float> transformed(static_cast<std::size_t>(longest));
    std::vector<float> boundaries(static_cast<std::size_t>(longest) + 1);
    std::vector<int> rowStart(static_cast<std::size_t>(longest));
    std::vector<float> column(static_cast<std::size_t>(height));

    for (int y = 0; y < height; ++y) {
        float *row = grid.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
        distanceTransform1D(row, width, transformed.data(), rowStart.data(), boundaries.data());
        std::copy(transformed.begin(), transformed.begin() + width, row);
    }

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            column[static_cast<std::size_t>(y)] =
                grid[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                     static_cast<std::size_t>(x)];
        }
        distanceTransform1D(column.data(), height, transformed.data(), rowStart.data(),
                            boundaries.data());
        for (int y = 0; y < height; ++y) {
            grid[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)] = transformed[static_cast<std::size_t>(y)];
        }
    }
}

// Turns a rasterized glyph atlas into a signed distance field: 0 outside, 0.5
// on the edge, 1 deep inside. The shader thresholds the middle of that range.
std::vector<std::uint8_t> buildDistanceField(const std::vector<std::uint8_t> &bitmap, int width,
                                             int height) {
    constexpr float far = 1e9f;
    std::vector<float> inside(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    std::vector<float> outside(inside.size());

    for (std::size_t i = 0; i < inside.size(); ++i) {
        const bool filled = bitmap[i] >= 128;
        inside[i] = filled ? 0.0f : far;
        outside[i] = filled ? far : 0.0f;
    }

    distanceTransform2D(inside, width, height);
    distanceTransform2D(outside, width, height);

    std::vector<std::uint8_t> field(inside.size());
    for (std::size_t i = 0; i < field.size(); ++i) {
        const float signedDistance = std::sqrt(outside[i]) - std::sqrt(inside[i]);
        const float normalized = 0.5f + signedDistance / (2.0f * Font::spread);
        field[i] = static_cast<std::uint8_t>(std::clamp(normalized, 0.0f, 1.0f) * 255.0f + 0.5f);
    }
    return field;
}

} // namespace

Font::~Font() {
    if (texture_ != 0) glDeleteTextures(1, &texture_);
}

const FontGlyph &Font::glyph(char c) const {
    const int index = (c >= static_cast<char>(firstChar) && c <= static_cast<char>(lastChar))
                          ? static_cast<int>(c) - firstChar
                          : static_cast<int>('?') - firstChar;
    return glyphs_[static_cast<std::size_t>(index)];
}

float Font::measure(const std::string &text, float pixelSize) const {
    const float scale = pixelSize / bakeSize;
    float width = 0.0f;
    for (const char c : text)
        width += glyph(c).advance * scale;
    return width;
}

float Font::ascent(float pixelSize) const {
    return ascent_ * pixelSize / bakeSize;
}
float Font::descent(float pixelSize) const {
    return descent_ * pixelSize / bakeSize;
}
float Font::lineHeight(float pixelSize) const {
    return (ascent_ + descent_ + lineGap_) * pixelSize / bakeSize;
}

bool Font::load(const std::string &assetPath) {
    const std::filesystem::path path = utils::resolveAssetPath(assetPath);
    const auto bytes = utils::readBinaryFile(path);
    if (!bytes || bytes->empty()) {
        OV_LOG_ERROR("Could not read font %s", path.string().c_str());
        return false;
    }

    stbtt_fontinfo info{};
    if (!stbtt_InitFont(&info, bytes->data(), 0)) {
        OV_LOG_ERROR("Not a usable TrueType font: %s", path.string().c_str());
        return false;
    }

    int rawAscent = 0;
    int rawDescent = 0;
    int rawLineGap = 0;
    stbtt_GetFontVMetrics(&info, &rawAscent, &rawDescent, &rawLineGap);
    const float scale = stbtt_ScaleForPixelHeight(&info, bakeSize);
    ascent_ = static_cast<float>(rawAscent) * scale;
    descent_ = -static_cast<float>(rawDescent) * scale;
    lineGap_ = static_cast<float>(rawLineGap) * scale;

    std::vector<std::uint8_t> bitmap(static_cast<std::size_t>(atlasWidth) *
                                     static_cast<std::size_t>(atlasHeight));
    std::array<stbtt_packedchar, charCount> packed{};

    stbtt_pack_context context{};
    if (!stbtt_PackBegin(&context, bitmap.data(), atlasWidth, atlasHeight, 0, atlasPadding,
                         nullptr)) {
        OV_LOG_ERROR("Could not start the font atlas packer");
        return false;
    }
    const int packedCount = stbtt_PackFontRange(&context, bytes->data(), 0, bakeSize, firstChar,
                                                charCount, packed.data());
    stbtt_PackEnd(&context);
    if (!packedCount) {
        OV_LOG_ERROR("Could not pack the font atlas, it is too small");
        return false;
    }

    // Only the packed area needs the distance transform and the GPU upload.
    int usedWidth = 1;
    int usedHeight = 1;
    for (const auto &glyph : packed) {
        usedWidth = std::max(usedWidth, static_cast<int>(glyph.x1) + 1);
        usedHeight = std::max(usedHeight, static_cast<int>(glyph.y1) + 1);
    }
    usedWidth = std::min(usedWidth, atlasWidth);
    usedHeight = std::min(usedHeight, atlasHeight);

    std::vector<std::uint8_t> cropped(static_cast<std::size_t>(usedWidth) *
                                      static_cast<std::size_t>(usedHeight));
    for (int y = 0; y < usedHeight; ++y) {
        const std::size_t sourceOffset = static_cast<std::size_t>(y) * atlasWidth;
        const std::size_t targetOffset = static_cast<std::size_t>(y) * usedWidth;
        std::copy(bitmap.begin() + static_cast<std::ptrdiff_t>(sourceOffset),
                  bitmap.begin() + static_cast<std::ptrdiff_t>(sourceOffset + usedWidth),
                  cropped.begin() + static_cast<std::ptrdiff_t>(targetOffset));
    }

    const std::vector<std::uint8_t> field = buildDistanceField(cropped, usedWidth, usedHeight);

    const float inverseWidth = 1.0f / static_cast<float>(usedWidth);
    const float inverseHeight = 1.0f / static_cast<float>(usedHeight);
    for (int i = 0; i < charCount; ++i) {
        const stbtt_packedchar &source = packed[static_cast<std::size_t>(i)];
        FontGlyph &target = glyphs_[static_cast<std::size_t>(i)];
        target.u0 = (static_cast<float>(source.x0) - spread) * inverseWidth;
        target.v0 = (static_cast<float>(source.y0) - spread) * inverseHeight;
        target.u1 = (static_cast<float>(source.x1) + spread) * inverseWidth;
        target.v1 = (static_cast<float>(source.y1) + spread) * inverseHeight;

        // Both quads and advances stay in bake pixels; drawing scales them by
        // pixelSize / bakeSize, exactly like the vertical metrics above.
        target.x0 = source.xoff - spread;
        target.y0 = source.yoff - spread;
        target.x1 = source.xoff2 + spread;
        target.y1 = source.yoff2 + spread;
        target.advance = source.xadvance;
    }

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, usedWidth, usedHeight, 0, GL_RED, GL_UNSIGNED_BYTE,
                 field.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    OV_LOG_INFO("Font %s baked into a %dx%d distance field atlas",
                std::filesystem::path(assetPath).filename().string().c_str(), usedWidth,
                usedHeight);
    return true;
}

} // namespace overloaded::renderer
