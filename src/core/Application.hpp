#pragma once

#include <memory>

#include "audio/AudioEngine.hpp"
#include "game/GameSession.hpp"
#include "platform/Window.hpp"
#include "renderer/Camera.hpp"
#include "renderer/RenderScene.hpp"
#include "renderer/Renderer.hpp"

namespace overloaded::core {

// Owns the window, renderer, audio and the game session, and runs the main loop.
class Application {
public:
    Application();
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int run();

private:
    game::PlayerInput gatherPlayerInput();
    renderer::RenderScene buildScene(float dt);
    void loadBestScore();
    void saveBestScore() const;
    void updateTitle();

    platform::Window window_;
    std::unique_ptr<renderer::Renderer> renderer_;
    audio::AudioEngine audio_;
    std::unique_ptr<game::GameSession> session_;
    renderer::Camera camera_;

    float time_ = 0.0f;
    float roll_ = 0.0f;
    float titleTimer_ = 0.0f;
};

}  // namespace overloaded::core
