#include "core/Application.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

#include "game/GameConfig.hpp"
#include "utils/FileUtils.hpp"
#include "utils/Logger.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::core {

namespace {

constexpr float mouseSensitivity = 0.0022f;  // radians per pixel
constexpr float maxFrameTime = 0.05f;
constexpr float baseFovDegrees = 80.0f;
constexpr float extraFovDegrees = 26.0f;

platform::Window::Config makeWindowConfig() {
    platform::Window::Config config;
    config.width = 1280;
    config.height = 720;
    config.title = "Overloaded";
    config.vsync = true;
    return config;
}

std::filesystem::path bestScorePath() { return utils::userDataDirectory() / "bestScore.txt"; }

}  // namespace

Application::Application() : window_(makeWindowConfig()) {
    int width = 0;
    int height = 0;
    window_.framebufferSize(width, height);
    renderer_ = std::make_unique<renderer::Renderer>(width, height);

    window_.setResizeCallback([this](int w, int h) {
        if (w > 0 && h > 0) renderer_->resize(w, h);
    });

    std::random_device device;
    session_ = std::make_unique<game::GameSession>(device());
    loadBestScore();
}

Application::~Application() = default;

void Application::loadBestScore() {
    const auto text = utils::readTextFile(bestScorePath());
    if (!text) return;
    try {
        session_->setBestDepth(std::stof(*text));
    } catch (const std::exception&) {
        OV_LOG_WARN("Ignoring unreadable best score file");
    }
}

void Application::saveBestScore() const {
    if (!utils::writeTextFile(bestScorePath(), std::to_string(session_->bestDepth()))) {
        OV_LOG_WARN("Could not save best score");
    }
}

game::PlayerInput Application::gatherPlayerInput() {
    using platform::Key;
    platform::Input& input = window_.input();

    game::PlayerInput result;
    result.move.x = (input.isDown(Key::D) || input.isDown(Key::Right) ? 1.0f : 0.0f) -
                    (input.isDown(Key::A) || input.isDown(Key::Left) ? 1.0f : 0.0f);
    result.move.y = (input.isDown(Key::W) || input.isDown(Key::Up) ? 1.0f : 0.0f) -
                    (input.isDown(Key::S) || input.isDown(Key::Down) ? 1.0f : 0.0f);

    const glm::vec2 mouse = input.mouseDelta();
    result.look = glm::vec2(mouse.x, -mouse.y) * mouseSensitivity;

    result.dive = input.isDown(Key::Space);
    result.brake = input.isDown(Key::LeftShift) || input.isDown(Key::LeftControl);
    return result;
}

renderer::RenderScene Application::buildScene(float dt) {
    const game::Player& player = session_->player();

    // Lean into sideways movement relative to the view.
    const float yaw = player.yaw();
    const glm::vec2 right(std::cos(yaw), std::sin(yaw));
    const float sideways = glm::dot(player.lateralVelocity(), right);
    const float targetRoll = -sideways * 0.012f;
    roll_ += (targetRoll - roll_) * std::min(1.0f, dt * 8.0f);

    const float speed01 = session_->speed01();
    const float fov = baseFovDegrees + extraFovDegrees * speed01;

    int width = 1;
    int height = 1;
    window_.framebufferSize(width, height);
    const float aspect = static_cast<float>(std::max(1, width)) / static_cast<float>(std::max(1, height));
    camera_.update(player.position(), yaw, player.tilt(), roll_, fov, aspect);

    renderer::RenderScene scene;
    scene.cameraPosition = camera_.position();
    scene.view = camera_.view();
    scene.projection = camera_.projection();
    scene.time = time_;
    scene.speed01 = speed01;
    scene.flash = session_->flash();
    scene.obstacles = &session_->field().obstacles();
    scene.depthMeters = static_cast<int>(session_->depth());
    scene.bestMeters = static_cast<int>(std::max(session_->bestDepth(), session_->depth()));
    scene.dead = session_->state() == game::GameSession::State::Dead;
    return scene;
}

void Application::updateTitle() {
    std::string title = "Overloaded  |  Depth " + std::to_string(static_cast<int>(session_->depth())) +
                        " m  |  Best " + std::to_string(static_cast<int>(session_->bestDepth())) + " m";
    if (session_->state() == game::GameSession::State::Dead) {
        title += session_->isNewBest() ? "  |  NEW BEST!  Press R to restart" : "  |  Press R to restart";
    }
    window_.setTitle(title);
}

int Application::run() {
    using platform::Key;

    double last = window_.timeSeconds();
    while (!window_.shouldClose()) {
        window_.input().beginFrame();
        window_.pollEvents();

        platform::Input& input = window_.input();
        if (input.wasPressed(Key::Escape)) window_.requestClose();
        if (input.wasPressed(Key::F11)) window_.toggleFullscreen();

        const double now = window_.timeSeconds();
        const float dt = std::clamp(static_cast<float>(now - last), 0.0f, maxFrameTime);
        last = now;
        time_ += dt;

        const bool restart = input.wasPressed(Key::R) || input.wasPressed(Key::Enter) || input.wasPressed(Key::Space);
        session_->update(dt, gatherPlayerInput(), restart);

        audio_.setIntensity(session_->state() == game::GameSession::State::Playing ? session_->speed01() : 0.0f);
        if (session_->consumeDeathEvent()) {
            audio_.playDeath();
            saveBestScore();
        }

        titleTimer_ += dt;
        if (titleTimer_ > 0.25f) {
            titleTimer_ = 0.0f;
            updateTitle();
        }

        renderer_->render(buildScene(dt));
        window_.swapBuffers();
    }

    saveBestScore();
    return 0;
}

}  // namespace overloaded::core
