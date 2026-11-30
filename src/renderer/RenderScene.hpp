#pragma once

#include <deque>

#include <glm/glm.hpp>

#include "game/Obstacle.hpp"
#include "renderer/UiFrame.hpp"

namespace overloaded::renderer {

// Everything the renderer needs for one frame. Built by the application from
// the game session, so the renderer never touches game state directly.
struct RenderScene {
    glm::vec3 cameraPosition{0.0f};
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};

    float time = 0.0f;
    float speed01 = 0.0f;  // 0..1, drives speed lines and aberration
    float flash = 0.0f;    // 0..1 red flash on death

    const std::deque<game::Obstacle>* obstacles = nullptr;

    int depthMeters = 0;
    int bestMeters = 0;
    bool showHud = true;

    // Menus and overlays, laid out by the application in framebuffer pixels.
    UiFrame ui;
};

}  // namespace overloaded::renderer
