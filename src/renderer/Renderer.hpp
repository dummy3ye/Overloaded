#pragma once

#include "renderer/Framebuffer.hpp"
#include "renderer/Font.hpp"
#include "renderer/HudRenderer.hpp"
#include "renderer/Mesh.hpp"
#include "renderer/RenderScene.hpp"
#include "renderer/Shader.hpp"

namespace overloaded::renderer {

// Pipeline: HDR scene (black voxel shaft + glowing rotors) -> bright pass ->
// blur -> composite (bloom, chromatic aberration, speed lines, tonemap) -> HUD.
class Renderer {
  public:
    Renderer(int width, int height);
    ~Renderer();

    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    void resize(int width, int height);
    void render(const RenderScene &scene);
    float measureText(const std::string &text, float size, bool bold = false,
                      float tracking = 0.0f) const;

  private:
    void renderScenePass(const RenderScene &scene);
    void renderBloom();
    void renderComposite(const RenderScene &scene);
    void renderHud(const RenderScene &scene);

    void drawBlade(const Shader &shader, const glm::mat4 &model, const glm::vec3 &color,
                   float stripe, bool cylinder, bool wedge = false) const;
    void drawFullscreenTriangle() const;
    static void bindTexture(int unit, GLuint texture);

    int width_;
    int height_;

    Shader tunnelShader_;
    Shader bladeShader_;
    Shader brightShader_;
    Shader blurShader_;
    Shader compositeShader_;

    Mesh cube_;
    Mesh cylinder_;
    Mesh wedgeBlade_;
    Mesh tube_;
    Font bodyFont_;
    Font boldFont_;
    HudRenderer hud_;

    Framebuffer sceneBuffer_;
    Framebuffer bloomA_;
    Framebuffer bloomB_;
    GLuint emptyVao_ = 0;
};

} // namespace overloaded::renderer
