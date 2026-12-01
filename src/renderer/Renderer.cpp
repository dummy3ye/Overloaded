#include "renderer/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

#include "game/GameConfig.hpp"
#include "renderer/MeshFactory.hpp"
#include "renderer/RotorTransform.hpp"
#include "utils/Logger.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::renderer {

namespace {

constexpr int maxLights = 12;
constexpr int bloomPasses = 5;
constexpr float tubeHeight = 420.0f;
constexpr int tubeSides = 32;
constexpr float voxelCellSize = 0.8f;
constexpr float voxelColumnsPerFace = 2.0f;

struct LightCandidate {
    float distance;
    glm::vec4 position; // xyz world position, w rotor angle
    glm::vec4 color;    // rgb color, w arm count
};

} // namespace

Renderer::Renderer(int width, int height)
    : width_(std::max(1, width)), height_(std::max(1, height)),
      tunnelShader_("shaders/tunnelVoxel.vert", "shaders/tunnelVoxel.frag"),
      bladeShader_("shaders/blade.vert", "shaders/blade.frag"),
      brightShader_("shaders/fullscreen.vert", "shaders/bloomBright.frag"),
      blurShader_("shaders/fullscreen.vert", "shaders/bloomBlur.frag"),
      compositeShader_("shaders/fullscreen.vert", "shaders/composite.frag"),
      cube_(meshFactory::createCube()), cylinder_(meshFactory::createCylinder(32)),
      wedgeBlade_(meshFactory::createWedgeBlade(game::config::wedgeTaper)),
      tube_(meshFactory::createTube(game::config::tunnelRadius, tubeHeight, tubeSides)) {
    glGenVertexArrays(1, &emptyVao_);
    resize(width_, height_);

    if (!bodyFont_.load("fonts/ChakraPetch-Regular.ttf")) {
        OV_LOG_ERROR("Menu text will not draw without the body font");
    }
    if (!boldFont_.load("fonts/ChakraPetch-Bold.ttf")) {
        OV_LOG_ERROR("Menu text will not draw without the bold font");
    }

    OV_LOG_INFO("OpenGL %s on %s", reinterpret_cast<const char *>(glGetString(GL_VERSION)),
                reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
}

Renderer::~Renderer() {
    if (emptyVao_ != 0) glDeleteVertexArrays(1, &emptyVao_);
}

void Renderer::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    sceneBuffer_.create(width_, height_, true);
    bloomA_.create(std::max(1, width_ / 2), std::max(1, height_ / 2), false);
    bloomB_.create(std::max(1, width_ / 2), std::max(1, height_ / 2), false);
}

void Renderer::render(const RenderScene &scene) {
    renderScenePass(scene);
    renderBloom();
    renderComposite(scene);
    renderHud(scene);
}

float Renderer::measureText(const std::string &text, float size, bool bold, float tracking) const {
    if (text.empty()) return 0.0f;
    const Font &font = bold ? boldFont_ : bodyFont_;
    if (!font.valid()) return 0.0f;
    return font.measure(text, size) + tracking * static_cast<float>(text.size() - 1);
}

void Renderer::bindTexture(int unit, GLuint texture) {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(GL_TEXTURE_2D, texture);
}

void Renderer::drawFullscreenTriangle() const {
    glBindVertexArray(emptyVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

void Renderer::drawBlade(const Shader &shader, const glm::mat4 &model, const glm::vec3 &color,
                         float stripe, bool cylinder, bool wedge) const {
    shader.setMat4("uModel", model);
    shader.setMat3("uNormalMat", glm::mat3(glm::transpose(glm::inverse(model))));
    shader.setVec3("uColor", color);
    shader.setFloat("uStripe", stripe);
    if (cylinder) {
        cylinder_.draw();
    } else if (wedge) {
        wedgeBlade_.draw();
    } else {
        cube_.draw();
    }
}

void Renderer::renderScenePass(const RenderScene &scene) {
    sceneBuffer_.bind();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    const glm::mat4 viewProjection = scene.projection * scene.view;

    // The nearest rotors light the black shaft walls with their own color.
    std::vector<LightCandidate> candidates;
    if (scene.obstacles) {
        for (const game::Obstacle &obstacle : *scene.obstacles) {
            if (obstacle.layers.empty() || obstacle.layers.front().arms.empty()) continue;
            const game::RotorLayer &layer = obstacle.layers.front();
            candidates.push_back(
                {std::abs(obstacle.y - scene.cameraPosition.y),
                 glm::vec4(0.0f, obstacle.y, 0.0f, layer.angle),
                 glm::vec4(layer.arms.front().color, static_cast<float>(layer.arms.size()))});
        }
    }
    std::sort(
        candidates.begin(), candidates.end(),
        [](const LightCandidate &a, const LightCandidate &b) { return a.distance < b.distance; });
    if (candidates.size() > static_cast<std::size_t>(maxLights)) candidates.resize(maxLights);

    std::vector<glm::vec4> lightPositions;
    std::vector<glm::vec4> lightColors;
    for (const LightCandidate &c : candidates) {
        lightPositions.push_back(c.position);
        lightColors.push_back(c.color);
    }

    tunnelShader_.use();
    tunnelShader_.setMat4("uViewProj", viewProjection);
    tunnelShader_.setVec3("uOffset", glm::vec3(0.0f, scene.cameraPosition.y, 0.0f));
    tunnelShader_.setVec3("uCameraPos", scene.cameraPosition);
    tunnelShader_.setFloat("uTime", scene.time);
    tunnelShader_.setFloat("uCellSize", voxelCellSize);
    tunnelShader_.setFloat("uColumnsPerFace", voxelColumnsPerFace);
    tunnelShader_.setInt("uLightCount", static_cast<int>(lightPositions.size()));
    tunnelShader_.setVec4Array("uLightPos", lightPositions.data(),
                               static_cast<int>(lightPositions.size()));
    tunnelShader_.setVec4Array("uLightColor", lightColors.data(),
                               static_cast<int>(lightColors.size()));
    tube_.draw();

    bladeShader_.use();
    bladeShader_.setMat4("uViewProj", viewProjection);
    bladeShader_.setVec3("uCameraPos", scene.cameraPosition);
    bladeShader_.setFloat("uTime", scene.time);

    if (scene.obstacles) {
        for (const game::Obstacle &obstacle : *scene.obstacles) {
            for (const game::RotorLayer &layer : obstacle.layers) {
                const glm::vec3 hubPosition(layer.hub.x, obstacle.y + layer.yOffset, layer.hub.y);

                for (const game::RotorArm &arm : layer.arms) {
                    const glm::mat4 model = rotorArmModelMatrix(hubPosition, layer, arm);
                    drawBlade(bladeShader_, model, arm.color, 1.0f, false, arm.wedge);
                }

                if (layer.hubRadius > 0.0f) {
                    glm::mat4 hubModel = glm::translate(glm::mat4(1.0f), hubPosition);
                    hubModel = glm::scale(hubModel,
                                          glm::vec3(layer.hubRadius * 2.0f, layer.thickness * 1.3f,
                                                    layer.hubRadius * 2.0f));
                    drawBlade(bladeShader_, hubModel, layer.hubColor * 1.15f, 0.0f, true);
                }
            }
        }
    }
}

void Renderer::renderBloom() {
    glDisable(GL_DEPTH_TEST);

    bloomA_.bind();
    brightShader_.use();
    bindTexture(0, sceneBuffer_.colorTexture());
    brightShader_.setInt("uScene", 0);
    drawFullscreenTriangle();

    blurShader_.use();
    blurShader_.setInt("uImage", 0);
    const glm::vec2 texel(1.0f / static_cast<float>(bloomA_.width()),
                          1.0f / static_cast<float>(bloomA_.height()));
    for (int i = 0; i < bloomPasses; ++i) {
        bloomB_.bind();
        bindTexture(0, bloomA_.colorTexture());
        blurShader_.setVec2("uDirection", glm::vec2(texel.x, 0.0f));
        drawFullscreenTriangle();

        bloomA_.bind();
        bindTexture(0, bloomB_.colorTexture());
        blurShader_.setVec2("uDirection", glm::vec2(0.0f, texel.y));
        drawFullscreenTriangle();
    }
}

void Renderer::renderComposite(const RenderScene &scene) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width_, height_);
    glDisable(GL_DEPTH_TEST);

    compositeShader_.use();
    bindTexture(0, sceneBuffer_.colorTexture());
    bindTexture(1, bloomA_.colorTexture());
    compositeShader_.setInt("uScene", 0);
    compositeShader_.setInt("uBloom", 1);
    compositeShader_.setFloat("uTime", scene.time);
    compositeShader_.setFloat("uSpeed", scene.speed01);
    compositeShader_.setFloat("uFlash", scene.flash);
    compositeShader_.setFloat("uAspect", static_cast<float>(width_) / static_cast<float>(height_));
    drawFullscreenTriangle();
}

void Renderer::renderHud(const RenderScene &scene) {
    const auto w = static_cast<float>(width_);
    const auto h = static_cast<float>(height_);
    const float margin = h * 0.04f;
    const float digitHeight = h * 0.07f;

    hud_.begin(width_, height_);

    if (scene.showHud) {
        // Speed gauge on the right edge.
        const float barWidth = std::max(4.0f, w * 0.004f);
        const float barMax = h * 0.5f;
        const float barHeight = barMax * scene.speed01;
        hud_.rect(w - margin - barWidth, h - margin - barMax, barWidth, barMax,
                  glm::vec4(1.0f, 1.0f, 1.0f, 0.10f));
        hud_.rect(w - margin - barWidth, h - margin - barHeight, barWidth, barHeight,
                  glm::vec4(glm::mix(glm::vec3(0.0f, 0.9f, 1.0f), glm::vec3(1.0f, 0.15f, 0.6f),
                                     scene.speed01),
                            0.9f));

        hud_.number(scene.depthMeters, margin, margin, digitHeight,
                    glm::vec4(1.0f, 1.0f, 1.0f, 0.95f));
        hud_.number(scene.bestMeters, margin, margin + digitHeight * 1.5f, digitHeight * 0.45f,
                    glm::vec4(1.0f, 1.0f, 1.0f, 0.40f));
    }

    hud_.draw(scene.ui, bodyFont_, boldFont_);
    hud_.end();
}

} // namespace overloaded::renderer
