#pragma once

#include "renderer/GlFunctions.hpp"

namespace overloaded::renderer {

// HDR (RGBA16F) render target with an optional depth renderbuffer.
class Framebuffer {
  public:
    Framebuffer() = default;
    ~Framebuffer();

    Framebuffer(const Framebuffer &) = delete;
    Framebuffer &operator=(const Framebuffer &) = delete;

    void create(int width, int height, bool withDepth);
    void resize(int width, int height) {
        create(width, height, hasDepth_);
    }
    void destroy();

    // Binds the framebuffer and sets the viewport to its size.
    void bind() const;

    GLuint colorTexture() const {
        return colorTexture_;
    }
    int width() const {
        return width_;
    }
    int height() const {
        return height_;
    }

  private:
    GLuint fbo_ = 0;
    GLuint colorTexture_ = 0;
    GLuint depthBuffer_ = 0;
    int width_ = 0;
    int height_ = 0;
    bool hasDepth_ = false;
};

} // namespace overloaded::renderer
