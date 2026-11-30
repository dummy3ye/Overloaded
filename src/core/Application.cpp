#include "core/Application.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <random>
#include <string>

#include "game/GameConfig.hpp"
#include "game/ObstacleFactory.hpp"
#include "utils/FileUtils.hpp"
#include "utils/Logger.hpp"
#include "utils/MathUtils.hpp"

namespace overloaded::core {

namespace {

constexpr float maxFrameTime = 0.05f;
constexpr float baseFovDegrees = 80.0f;
constexpr float extraFovDegrees = 26.0f;
constexpr float baseMouseSensitivity = 0.0022f; // radians per pixel at 1.0
constexpr float deathInputDelay = 0.45f;        // ignore confirm right after dying

const glm::vec4 uiWhite{0.93f, 0.97f, 1.00f, 1.0f};
const glm::vec4 uiAccent{0.10f, 0.90f, 1.00f, 1.0f};
const glm::vec4 uiPink{1.00f, 0.24f, 0.55f, 1.0f};
const glm::vec4 uiDim{0.62f, 0.70f, 0.78f, 1.0f};
const glm::vec4 panelFill{0.010f, 0.020f, 0.032f, 0.74f};

std::filesystem::path settingsPath() {
    return utils::userDataDirectory() / "settings.ini";
}
std::filesystem::path bestScorePath() {
    return utils::userDataDirectory() / "bestScore.txt";
}

Settings loadSettings() {
    Settings settings;
    settings.load(settingsPath());
    return settings;
}

platform::Window::Config makeWindowConfig(const Settings &settings) {
    platform::Window::Config config;
    config.width = 1280;
    config.height = 720;
    config.title = "Overloaded";
    config.vsync = settings.vsync;
    config.fullscreen = settings.fullscreen;
    return config;
}

std::string percentText(float value) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d%%", static_cast<int>(std::lround(value * 100.0f)));
    return buffer;
}

std::string sensitivityText(float value) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%.2fX", static_cast<double>(value));
    return buffer;
}

renderer::UiText makeText(std::string text, float x, float y, float size, const glm::vec4 &color,
                          renderer::TextAlign align, bool bold = false, float glow = 0.0f,
                          float tracking = 0.0f, bool underline = false) {
    renderer::UiText item;
    item.text = std::move(text);
    item.x = x;
    item.y = y;
    item.size = size;
    item.color = color;
    item.align = align;
    item.bold = bold;
    item.glow = glow;
    item.tracking = tracking;
    item.underline = underline;
    return item;
}

} // namespace

Application::Application()
    : settings_(loadSettings()), window_(makeWindowConfig(settings_)),
      backdrop_(std::random_device{}()) {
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
    applySettings();
    setScreen(Screen::Home);
}

Application::~Application() = default;

void Application::applySettings() {
    window_.setVsync(settings_.vsync);
    window_.setFullscreen(settings_.fullscreen);
    audio_.setVolume(settings_.volume);
}

void Application::saveSettings() const {
    if (!settings_.save(settingsPath())) OV_LOG_WARN("Could not save settings");
}

void Application::loadBestScore() {
    const auto text = utils::readTextFile(bestScorePath());
    if (!text) return;
    try {
        session_->setBestDepth(std::stof(*text));
    } catch (const std::exception &) {
        OV_LOG_WARN("Ignoring unreadable best score file");
    }
}

void Application::saveBestScore() const {
    if (!utils::writeTextFile(bestScorePath(), std::to_string(session_->bestDepth()))) {
        OV_LOG_WARN("Could not save best score");
    }
}

void Application::setScreen(Screen screen) {
    screen_ = screen;
    screenTime_ = 0.0f;
    hits_.clear();
    repeatDirection_ = 0;
    repeatTimer_ = 0.0f;
    repeatFired_ = false;
    // Menus need a pointer; the flight needs a captured, raw mouse.
    window_.setCursorCaptured(screen == Screen::Playing);
}

void Application::startRun() {
    session_->setRotorPreferences(settings_.rotors);
    session_->restart();
    roll_ = 0.0f;
    // Space is also the dive key; do not dive on the confirmation press that
    // started the run. The flag clears as soon as Space comes back up.
    suppressDive_ = window_.input().isDown(platform::Key::Space);
    repeatDirection_ = 0;
    repeatTimer_ = 0.0f;
    repeatFired_ = false;
    setScreen(Screen::Playing);
}

void Application::refreshCustomizePreview() {
    game::RotorFamily family = game::RotorFamily::Default;
    int variant = settings_.rotors.defaultVariant;
    if (customizeIndex_ == 1) {
        family = game::RotorFamily::Wedge;
        variant = settings_.rotors.wedgeVariant;
    } else if (customizeIndex_ == 2) {
        family = game::RotorFamily::Grid;
        variant = settings_.rotors.gridVariant;
    } else if (customizeIndex_ >= 3) {
        if (settings_.rotors.wedgeEnabled && !settings_.rotors.defaultEnabled) {
            family = game::RotorFamily::Wedge;
            variant = settings_.rotors.wedgeVariant;
        } else if (settings_.rotors.gridEnabled && !settings_.rotors.defaultEnabled &&
                   !settings_.rotors.wedgeEnabled) {
            family = game::RotorFamily::Grid;
            variant = settings_.rotors.gridVariant;
        }
    }

    utils::Random rng(0xC0570u + static_cast<std::uint32_t>(family) * 31u +
                      static_cast<std::uint32_t>(variant) * 7u +
                      static_cast<std::uint32_t>(settings_.rotors.theme) * 13u);
    previewObstacles_.clear();
    previewObstacles_.push_back(game::ObstacleFactory::createFamily(
        family, rng, 0.0f, 0.2f, variant, settings_.rotors.theme));
}

bool Application::confirmPressed() {
    using platform::Key;
    const platform::Input &input = window_.input();
    return input.wasPressed(Key::Enter) || input.wasPressed(Key::Space);
}

bool Application::backPressed() {
    return window_.input().wasPressed(platform::Key::Escape);
}

void Application::navigate(int &index, int count) {
    using platform::Key;
    if (count <= 0) return;
    const platform::Input &input = window_.input();
    if (input.wasPressed(Key::Up) || input.wasPressed(Key::W)) index = (index + count - 1) % count;
    if (input.wasPressed(Key::Down) || input.wasPressed(Key::S)) index = (index + 1) % count;
    index = std::clamp(index, 0, count - 1);
}

void Application::updatePointer() {
    int framebufferWidth = 1;
    int framebufferHeight = 1;
    int windowWidth = 1;
    int windowHeight = 1;
    window_.framebufferSize(framebufferWidth, framebufferHeight);
    window_.windowSize(windowWidth, windowHeight);

    const glm::vec2 position = window_.input().mousePosition();
    pointer_.x = position.x * static_cast<float>(framebufferWidth) /
                 static_cast<float>(std::max(1, windowWidth));
    pointer_.y = position.y * static_cast<float>(framebufferHeight) /
                 static_cast<float>(std::max(1, windowHeight));
}

int Application::itemAt(const glm::vec2 &point) const {
    // hits_ belongs to the layout drawn last frame; ignore it during the first
    // frame of a new screen.
    if (hitsScreen_ != screen_) return -1;
    for (const HitArea &area : hits_) {
        if (point.x >= area.x && point.x <= area.x + area.width && point.y >= area.y &&
            point.y <= area.y + area.height) {
            return area.index;
        }
    }
    return -1;
}

int Application::hoveredItem() const {
    // Only react when the pointer actually moved, so keyboard navigation and a
    // resting cursor do not fight over the selection.
    if (window_.input().mouseDelta() == glm::vec2(0.0f)) return -1;
    return itemAt(pointer_);
}

int Application::clickedItem() const {
    // Clicks hit test the pointer directly; a stationary cursor must still work.
    if (!window_.input().mousePressed()) return -1;
    return itemAt(pointer_);
}

const Application::HitArea *Application::hitArea(int index) const {
    for (const HitArea &area : hits_) {
        if (area.index == index) return &area;
    }
    return nullptr;
}

void Application::update(float dt) {
    updatePointer();

    switch (screen_) {
    case Screen::Home:
        updateHome(dt);
        break;
    case Screen::PlayMenu:
        updatePlayMenu(dt);
        break;
    case Screen::Customize:
        updateCustomize(dt);
        break;
    case Screen::Settings:
        updateSettings(dt);
        break;
    case Screen::Playing:
        updatePlaying(dt);
        break;
    case Screen::Paused:
        updatePaused(dt);
        break;
    case Screen::GameOver:
        updateGameOver(dt);
        break;
    }
}

void Application::updateHome(float dt) {
    backdrop_.update(dt);

    navigate(homeIndex_, 3);
    const int hover = hoveredItem();
    if (hover >= 0) homeIndex_ = hover;
    const int click = clickedItem();
    if (click >= 0) homeIndex_ = click;

    if (!(confirmPressed() || click >= 0)) {
        if (backPressed()) window_.requestClose();
        return;
    }

    if (homeIndex_ == 0) {
        playIndex_ = 0;
        setScreen(Screen::PlayMenu);
    } else if (homeIndex_ == 1) {
        settingsReturn_ = Screen::Home;
        setScreen(Screen::Settings);
    } else {
        window_.requestClose();
    }
}

void Application::updatePlayMenu(float dt) {
    backdrop_.update(dt);

    constexpr int itemCount = 3;
    if (backPressed()) {
        setScreen(Screen::Home);
        return;
    }

    navigate(playIndex_, itemCount);
    const int hover = hoveredItem();
    if (hover >= 0) playIndex_ = hover;
    const int click = clickedItem();
    if (click >= 0) playIndex_ = click;
    if (!(confirmPressed() || click >= 0)) return;

    if (playIndex_ == 0) {
        startRun();
    } else if (playIndex_ == 1) {
        customizeIndex_ = 0;
        customizeMessage_.clear();
        refreshCustomizePreview();
        setScreen(Screen::Customize);
    } else {
        setScreen(Screen::Home);
    }
}

void Application::updateCustomize(float dt) {
    using platform::Key;
    constexpr int itemCount = 6;
    platform::Input &input = window_.input();
    backdrop_.update(dt);
    customizeMessageTimer_ = std::max(0.0f, customizeMessageTimer_ - dt);
    if (customizeMessageTimer_ == 0.0f) customizeMessage_.clear();
    for (game::Obstacle &obstacle : previewObstacles_)
        obstacle.update(dt);

    if (backPressed()) {
        setScreen(Screen::PlayMenu);
        return;
    }

    const int previousIndex = customizeIndex_;
    navigate(customizeIndex_, itemCount);
    const int hover = hoveredItem();
    if (hover >= 0 && hover < itemCount) customizeIndex_ = hover;
    const int click = clickedItem();

    const bool pressedLeft = input.wasPressed(Key::Left) || input.wasPressed(Key::A);
    const bool pressedRight = input.wasPressed(Key::Right) || input.wasPressed(Key::D);
    bool left = pressedLeft;
    bool right = pressedRight;
    const int direction = (input.isDown(Key::Right) || input.isDown(Key::D) ? 1 : 0) -
                          (input.isDown(Key::Left) || input.isDown(Key::A) ? 1 : 0);
    constexpr float repeatInitialDelay = 0.38f;
    constexpr float repeatInterval = 0.12f;
    if (direction == 0) {
        repeatDirection_ = 0;
        repeatTimer_ = 0.0f;
        repeatFired_ = false;
    } else if (direction != repeatDirection_) {
        repeatDirection_ = direction;
        repeatTimer_ = 0.0f;
        repeatFired_ = false;
    } else {
        repeatTimer_ += dt;
        const float threshold = repeatFired_ ? repeatInterval : repeatInitialDelay;
        if (repeatTimer_ >= threshold) {
            repeatTimer_ = 0.0f;
            repeatFired_ = true;
            left = left || direction < 0;
            right = right || direction > 0;
        }
    }

    bool toggleRequested = confirmPressed();
    bool changed = false;

    // Handle discrete button clicks
    if (click == 10) {
        settings_.rotors.cycleVariant(game::RotorFamily::Default, -1);
        customizeIndex_ = 0;
        changed = true;
    } else if (click == 11) {
        settings_.rotors.cycleVariant(game::RotorFamily::Default, 1);
        customizeIndex_ = 0;
        changed = true;
    } else if (click == 12) {
        customizeIndex_ = 0;
        if (!settings_.rotors.toggleFamily(game::RotorFamily::Default)) {
            customizeMessage_ = "AT LEAST ONE ROTOR FAMILY MUST STAY ENABLED";
            customizeMessageTimer_ = 2.5f;
        } else {
            changed = true;
        }
    } else if (click == 20) {
        settings_.rotors.cycleVariant(game::RotorFamily::Wedge, -1);
        customizeIndex_ = 1;
        changed = true;
    } else if (click == 21) {
        settings_.rotors.cycleVariant(game::RotorFamily::Wedge, 1);
        customizeIndex_ = 1;
        changed = true;
    } else if (click == 22) {
        customizeIndex_ = 1;
        if (!settings_.rotors.toggleFamily(game::RotorFamily::Wedge)) {
            customizeMessage_ = "AT LEAST ONE ROTOR FAMILY MUST STAY ENABLED";
            customizeMessageTimer_ = 2.5f;
        } else {
            changed = true;
        }
    } else if (click == 30) {
        settings_.rotors.cycleVariant(game::RotorFamily::Grid, -1);
        customizeIndex_ = 2;
        changed = true;
    } else if (click == 31) {
        settings_.rotors.cycleVariant(game::RotorFamily::Grid, 1);
        customizeIndex_ = 2;
        changed = true;
    } else if (click == 32) {
        customizeIndex_ = 2;
        if (!settings_.rotors.toggleFamily(game::RotorFamily::Grid)) {
            customizeMessage_ = "AT LEAST ONE ROTOR FAMILY MUST STAY ENABLED";
            customizeMessageTimer_ = 2.5f;
        } else {
            changed = true;
        }
    } else if (click == 40) {
        settings_.rotors.cycleTheme(-1);
        customizeIndex_ = 3;
        changed = true;
    } else if (click == 41) {
        settings_.rotors.cycleTheme(1);
        customizeIndex_ = 3;
        changed = true;
    } else if (click == 4 || (customizeIndex_ == 4 && (toggleRequested || click == 4))) {
        settings_.rotors.resetToDefaults();
        customizeIndex_ = 4;
        customizeMessage_ = "CUSTOMIZATION RESET TO DEFAULTS";
        customizeMessageTimer_ = 2.0f;
        changed = true;
    } else if (click == 5 || (customizeIndex_ == 5 && toggleRequested)) {
        setScreen(Screen::PlayMenu);
        return;
    } else if (click >= 0 && click < itemCount) {
        customizeIndex_ = click;
    }

    // Handle keyboard navigation actions
    const game::RotorFamily families[] = {game::RotorFamily::Default, game::RotorFamily::Wedge,
                                          game::RotorFamily::Grid};
    const int step = (right ? 1 : 0) - (left ? 1 : 0);
    if (customizeIndex_ < 3) {
        if (step != 0) {
            settings_.rotors.cycleVariant(families[customizeIndex_], step);
            changed = true;
        } else if (toggleRequested) {
            if (!settings_.rotors.toggleFamily(families[customizeIndex_])) {
                customizeMessage_ = "AT LEAST ONE ROTOR FAMILY MUST STAY ENABLED";
                customizeMessageTimer_ = 2.5f;
            } else {
                changed = true;
            }
        }
    } else if (customizeIndex_ == 3) {
        if (step != 0) {
            settings_.rotors.cycleTheme(step);
            changed = true;
        } else if (toggleRequested) {
            settings_.rotors.cycleTheme(1);
            changed = true;
        }
    }

    if (customizeIndex_ != previousIndex || changed) refreshCustomizePreview();

    if (changed) {
        settings_.clamp();
        saveSettings();
    }
}

void Application::updateSettings(float dt) {
    using platform::Key;
    constexpr int rowCount = 7;
    platform::Input &input = window_.input();

    if (backPressed()) {
        setScreen(settingsReturn_);
        return;
    }

    navigate(settingsIndex_, rowCount);
    const int hover = hoveredItem();
    if (hover >= 0) settingsIndex_ = hover;
    const int click = clickedItem();
    if (click >= 0) settingsIndex_ = click;

    // Left and right step once on press, then repeat while held.
    const bool pressedLeft = input.wasPressed(Key::Left) || input.wasPressed(Key::A);
    const bool pressedRight = input.wasPressed(Key::Right) || input.wasPressed(Key::D);
    bool left = pressedLeft;
    bool right = pressedRight;

    const int direction = (input.isDown(Key::Right) || input.isDown(Key::D) ? 1 : 0) -
                          (input.isDown(Key::Left) || input.isDown(Key::A) ? 1 : 0);
    constexpr float repeatInitialDelay = 0.38f;
    constexpr float repeatInterval = 0.12f;
    if (direction == 0) {
        repeatDirection_ = 0;
        repeatTimer_ = 0.0f;
        repeatFired_ = false;
    } else if (direction != repeatDirection_) {
        repeatDirection_ = direction;
        repeatTimer_ = 0.0f;
        repeatFired_ = false;
    } else {
        repeatTimer_ += dt;
        const float threshold = repeatFired_ ? repeatInterval : repeatInitialDelay;
        if (repeatTimer_ >= threshold) {
            repeatTimer_ = 0.0f;
            repeatFired_ = true;
            left = left || direction < 0;
            right = right || direction > 0;
        }
    }

    // Clicking a row nudges a slider toward the side that was clicked, and
    // toggles switches.
    if (click >= 0) {
        if (const HitArea *area = hitArea(click)) {
            if (pointer_.x < area->x + area->width * 0.5f) {
                left = true;
            } else {
                right = true;
            }
        }
    }

    const bool activated = confirmPressed() || click >= 0;
    bool changed = false;

    switch (settingsIndex_) {
    case 0:
        if (left || right || activated) {
            const float step = left ? -0.1f : 0.1f;
            settings_.mouseSensitivity = std::clamp(settings_.mouseSensitivity + step, 0.25f, 3.0f);
            changed = true;
        }
        break;
    case 1:
        if (left || right || activated) {
            const float step = left ? -0.05f : 0.05f;
            settings_.cameraMotion = std::clamp(settings_.cameraMotion + step, 0.0f, 1.0f);
            changed = true;
        }
        break;
    case 2:
        if (left || right || activated) {
            const float step = left ? -0.05f : 0.05f;
            settings_.volume = std::clamp(settings_.volume + step, 0.0f, 1.0f);
            changed = true;
        }
        break;
    case 3:
        if (activated || pressedLeft || pressedRight) {
            settings_.fullscreen = !settings_.fullscreen;
            changed = true;
        }
        break;
    case 4:
        if (activated || pressedLeft || pressedRight) {
            settings_.vsync = !settings_.vsync;
            changed = true;
        }
        break;
    case 5:
        if (activated) {
            settings_ = Settings{};
            changed = true;
        }
        break;
    default:
        if (activated) {
            saveSettings();
            setScreen(settingsReturn_);
        }
        break;
    }

    if (changed) {
        applySettings();
        saveSettings();
    }
}

void Application::updatePlaying(float dt) {
    if (backPressed()) {
        setScreen(Screen::Paused);
        audio_.setIntensity(0.0f);
        return;
    }

    session_->update(dt, gatherPlayerInput(), false);
    audio_.setIntensity(session_->speed01());

    if (session_->consumeDeathEvent()) {
        audio_.playDeath();
        saveBestScore();
    }
    if (session_->state() == game::GameSession::State::Dead) {
        audio_.setIntensity(0.0f);
        setScreen(Screen::GameOver);
    }
}

void Application::updatePaused(float) {
    constexpr int itemCount = 3;

    if (backPressed()) {
        setScreen(Screen::Playing);
        return;
    }

    navigate(pauseIndex_, itemCount);
    const int hover = hoveredItem();
    if (hover >= 0) pauseIndex_ = hover;
    const int click = clickedItem();
    if (click >= 0) pauseIndex_ = click;

    if (!(confirmPressed() || click >= 0)) return;

    if (pauseIndex_ == 0) {
        setScreen(Screen::Playing);
    } else if (pauseIndex_ == 1) {
        settingsReturn_ = Screen::Paused;
        setScreen(Screen::Settings);
    } else {
        setScreen(Screen::Home);
    }
}

void Application::updateGameOver(float dt) {
    platform::Input &input = window_.input();
    constexpr int itemCount = 2;

    // Keep the world turning in slow motion while the numbers are on screen.
    session_->update(dt, game::PlayerInput{}, false);

    const bool ready = screenTime_ > deathInputDelay;
    if (!ready) return;

    if (backPressed()) {
        setScreen(Screen::Home);
        return;
    }
    if (input.wasPressed(platform::Key::R)) {
        startRun();
        return;
    }

    navigate(overIndex_, itemCount);
    const int hover = hoveredItem();
    if (hover >= 0) overIndex_ = hover;
    const int click = clickedItem();
    if (click >= 0) overIndex_ = click;

    if (!(confirmPressed() || click >= 0)) return;

    if (overIndex_ == 0) {
        startRun();
    } else {
        setScreen(Screen::Home);
    }
}

game::PlayerInput Application::gatherPlayerInput() {
    using platform::Key;
    platform::Input &input = window_.input();

    game::PlayerInput result;
    result.move.x = (input.isDown(Key::D) || input.isDown(Key::Right) ? 1.0f : 0.0f) -
                    (input.isDown(Key::A) || input.isDown(Key::Left) ? 1.0f : 0.0f);
    result.move.y = (input.isDown(Key::W) || input.isDown(Key::Up) ? 1.0f : 0.0f) -
                    (input.isDown(Key::S) || input.isDown(Key::Down) ? 1.0f : 0.0f);

    const glm::vec2 mouse = input.mouseDelta();
    result.look = glm::vec2(mouse.x, -mouse.y) * baseMouseSensitivity * settings_.mouseSensitivity;

    if (!input.isDown(Key::Space)) suppressDive_ = false;
    result.dive = input.isDown(Key::Space) && !suppressDive_;
    result.brake = input.isDown(Key::LeftShift) || input.isDown(Key::LeftControl);
    return result;
}

renderer::RenderScene Application::buildScene(float dt) {
    const bool inRun =
        screen_ == Screen::Playing || screen_ == Screen::Paused || screen_ == Screen::GameOver;
    const game::Player &player = session_->player();

    glm::vec3 position(0.0f);
    float yaw = 0.0f;
    float tilt = 0.0f;
    std::deque<game::Obstacle> const *obstacles = nullptr;
    float speed01 = 0.0f;

    if (inRun) {
        position = player.position();
        yaw = player.yaw();
        tilt = player.tilt();
        obstacles = &session_->field().obstacles();
        speed01 = session_->speed01();
    } else {
        position = glm::vec3(0.0f, -backdrop_.distance(), 0.0f);
        yaw = backdrop_.yaw();
        tilt = 0.14f;
        obstacles = &backdrop_.obstacles();
        speed01 = 0.18f;
        if (screen_ == Screen::Customize) {
            const glm::vec3 rightDir(std::cos(yaw), 0.0f, std::sin(yaw));
            position -= rightDir * 3.3f;
            if (!previewObstacles_.empty()) previewObstacles_.front().y = position.y - 12.0f;
            obstacles = &previewObstacles_;
        }
    }

    // Lean into sideways movement relative to the view. Camera motion lets the
    // player tone the roll, the FOV punch and the speed lines down.
    const float motion = settings_.cameraMotion;
    const glm::vec2 right(std::cos(yaw), std::sin(yaw));
    const float sideways = inRun ? glm::dot(player.lateralVelocity(), right) : 0.0f;
    const float targetRoll = -sideways * 0.012f * motion;
    roll_ += (targetRoll - roll_) * std::min(1.0f, dt * 8.0f);

    const float fov = baseFovDegrees + extraFovDegrees * speed01 * motion;

    int width = 1;
    int height = 1;
    window_.framebufferSize(width, height);
    const float aspect =
        static_cast<float>(std::max(1, width)) / static_cast<float>(std::max(1, height));
    camera_.update(position, yaw, tilt, roll_, fov, aspect);

    renderer::RenderScene scene;
    scene.cameraPosition = camera_.position();
    scene.view = camera_.view();
    scene.projection = camera_.projection();
    scene.time = time_;
    scene.speed01 = speed01 * motion;
    scene.flash = session_->flash();
    scene.obstacles = obstacles;
    scene.depthMeters = static_cast<int>(session_->depth());
    scene.bestMeters = static_cast<int>(std::max(session_->bestDepth(), session_->depth()));
    scene.showHud = screen_ == Screen::Playing || screen_ == Screen::Paused;
    return scene;
}

void Application::buildUi(renderer::UiFrame &ui, int width, int height) {
    hits_.clear();
    hitsScreen_ = screen_;

    const float w = static_cast<float>(std::max(1, width));
    const float h = static_cast<float>(std::max(1, height));
    const float scale = std::clamp(h / 720.0f, 0.75f, 2.5f);

    switch (screen_) {
    case Screen::Home:
        buildHome(ui, w, h, scale);
        break;
    case Screen::PlayMenu:
        buildPlayMenu(ui, w, h, scale);
        break;
    case Screen::Customize:
        buildCustomize(ui, w, h, scale);
        break;
    case Screen::Settings:
        buildSettings(ui, w, h, scale);
        break;
    case Screen::Paused:
        buildPause(ui, w, h, scale);
        break;
    case Screen::GameOver:
        buildGameOver(ui, w, h, scale);
        break;
    case Screen::Playing:
        break;
    }
}

void Application::addMenu(renderer::UiFrame &ui, float w, float firstY, float rowHeight, float size,
                          const std::string *labels, int count, int selected) {
    const float bandWidth = 380.0f * (size / 28.0f);
    for (int i = 0; i < count; ++i) {
        const bool active = i == selected;
        const float y = firstY + static_cast<float>(i) * rowHeight;
        ui.texts.push_back(makeText(labels[i], w * 0.5f, y, size, active ? uiAccent : uiDim,
                                    renderer::TextAlign::Center, active, active ? 0.55f : 0.0f,
                                    0.0f, active));
        hits_.push_back({w * 0.5f - bandWidth * 0.5f, y - size * 0.35f, bandWidth, size * 1.6f, i});
    }
}

void Application::buildHome(renderer::UiFrame &ui, float w, float h, float scale) {
    ui.rects.push_back({0.0f, 0.0f, w, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.52f)});

    const float x = w * 0.07f;
    const float titleSize = 78.0f * scale;
    const float titleY = h * 0.20f;

    // 1. Cyberpunk Glitch & Animation for Title "OVERLOADED"
    // Multiple glitch windows with varying intensity for organic feel.
    const float cycle1 = std::fmod(time_, 3.8f);
    const float cycle2 = std::fmod(time_ + 1.7f, 5.3f);
    const float cycle3 = std::fmod(time_ + 0.4f, 2.1f);
    const int glitchLevel =
        (cycle1 < 0.22f ? 2 : 0) + (cycle2 < 0.14f ? 1 : 0) + (cycle3 < 0.08f ? 3 : 0);
    const bool isGlitching = glitchLevel > 0;
    const float intensity = std::min(static_cast<float>(glitchLevel) / 3.0f, 1.0f);

    std::string titleStr = "OVERLOADED";
    float titleJitterX = 0.0f;
    float titleJitterY = 0.0f;

    if (isGlitching) {
        // Jitter scales with intensity
        titleJitterX = std::sin(time_ * 80.0f) * (2.0f + 5.0f * intensity) * scale;
        titleJitterY = std::cos(time_ * 60.0f) * (1.0f + 3.0f * intensity) * scale;

        // Per-character corruption from a cyber charset
        const char glyphs[] = "0137_#@$%!<>/\\|";
        const int glyphCount = sizeof(glyphs) - 1;
        const int seed = static_cast<int>(time_ * 45.0f);
        // Corrupt 1-4 characters depending on intensity
        const int corruptions = 1 + static_cast<int>(intensity * 3.0f);
        for (int c = 0; c < corruptions; ++c) {
            const int charIdx =
                ((seed * 7 + c * 13 + static_cast<int>(time_ * (17 + c * 3))) % 10 + 10) % 10;
            const int glyphIdx =
                ((seed * 11 + c * 31 + static_cast<int>(time_ * (23 + c * 7))) % glyphCount +
                 glyphCount) %
                glyphCount;
            titleStr[charIdx] = glyphs[glyphIdx];
        }

        // Chromatic split — wider split at higher intensity
        const float splitX = (3.0f + 4.0f * intensity) * scale;
        const float splitY = (0.5f + 1.5f * intensity) * scale;
        ui.texts.push_back(makeText(titleStr, x + titleJitterX - splitX,
                                    titleY + titleJitterY + splitY, titleSize,
                                    glm::vec4(1.0f, 0.08f, 0.40f, 0.55f + 0.25f * intensity),
                                    renderer::TextAlign::Left, true, 0.8f, 1.5f * scale));
        ui.texts.push_back(makeText(titleStr, x + titleJitterX + splitX,
                                    titleY + titleJitterY - splitY, titleSize,
                                    glm::vec4(0.0f, 0.88f, 1.00f, 0.55f + 0.25f * intensity),
                                    renderer::TextAlign::Left, true, 0.8f, 1.5f * scale));

        // Horizontal glitch slices — number and thickness scale with intensity
        const int sliceCount = 2 + static_cast<int>(intensity * 3.0f);
        for (int s = 0; s < sliceCount; ++s) {
            const float phase = time_ * (35.0f + static_cast<float>(s) * 12.0f);
            const float frac =
                std::fmod(std::abs(std::sin(phase + static_cast<float>(s) * 2.3f)), 1.0f);
            const float sliceY = titleY + frac * titleSize;
            const float sliceW = (200.0f + 280.0f * std::abs(std::cos(phase * 0.7f))) * scale;
            const float sliceH = (1.2f + 2.0f * intensity) * scale;
            const float offsetX =
                std::sin(phase * 1.3f) * 30.0f * scale * intensity + x - 10.0f * scale;
            const bool cyan = (s % 2 == 0);
            ui.rects.push_back({offsetX, sliceY, sliceW, sliceH,
                                cyan ? glm::vec4(0.0f, 0.92f, 1.0f, 0.45f + 0.25f * intensity)
                                     : glm::vec4(1.0f, 0.12f, 0.50f, 0.35f + 0.25f * intensity)});
        }

        // Block displacement — a shifted duplicate of part of the title
        if (intensity > 0.5f) {
            const float blockShift = std::sin(time_ * 50.0f) * 12.0f * scale;
            ui.texts.push_back(makeText(titleStr.substr(0, 5), x + titleJitterX + blockShift,
                                        titleY + titleJitterY + 2.0f * scale, titleSize,
                                        glm::vec4(0.95f, 0.95f, 1.0f, 0.35f),
                                        renderer::TextAlign::Left, true, 0.4f, 1.5f * scale));
        }
    } else {
        // Ambient chromatic drift with slow breathing amplitude
        const float breathe = 0.6f + 0.4f * std::sin(time_ * 1.1f);
        const float drift = std::sin(time_ * 2.2f) * 1.8f * breathe * scale;
        const float driftY = std::cos(time_ * 1.7f) * 0.6f * scale;
        ui.texts.push_back(makeText(titleStr, x - drift, titleY + driftY, titleSize,
                                    glm::vec4(1.0f, 0.12f, 0.45f, 0.18f + 0.12f * breathe),
                                    renderer::TextAlign::Left, true, 0.25f, 1.5f * scale));
        ui.texts.push_back(makeText(titleStr, x + drift, titleY - driftY, titleSize,
                                    glm::vec4(0.0f, 0.85f, 1.00f, 0.18f + 0.12f * breathe),
                                    renderer::TextAlign::Left, true, 0.25f, 1.5f * scale));

        // Faint ambient scanline that drifts down through the title
        const float scanY = titleY + std::fmod(time_ * 18.0f, titleSize * 1.3f);
        if (scanY < titleY + titleSize) {
            ui.rects.push_back({x - 5.0f * scale, scanY, 460.0f * scale, 1.0f * scale,
                                glm::vec4(0.0f, 0.90f, 1.0f, 0.08f + 0.06f * breathe)});
        }
    }

    // Main title text with pulsing glow
    const float titleGlow = 0.45f + 0.30f * std::sin(time_ * 3.0f);
    ui.texts.push_back(makeText(titleStr, x + titleJitterX, titleY + titleJitterY, titleSize,
                                uiWhite, renderer::TextAlign::Left, true, titleGlow, 1.5f * scale));

    // 2. Animated Selection Menu Items
    const std::string items[3] = {"PLAY", "SETTINGS", "QUIT"};
    const float itemSize = 30.0f * scale;
    const float firstY = h * 0.43f;
    const float rowHeight = 66.0f * scale;
    for (int i = 0; i < 3; ++i) {
        const bool active = i == homeIndex_;
        const float y = firstY + static_cast<float>(i) * rowHeight;

        if (active) {
            const float pulse = 0.5f + 0.5f * std::sin(time_ * 6.0f);
            const float barH = itemSize * (0.65f + 0.20f * pulse);
            const float barY = y + (itemSize - barH) * 0.5f;

            // Primary accent bar
            ui.rects.push_back({x - 22.0f * scale, barY, 4.0f * scale, barH,
                                glm::vec4(glm::vec3(uiAccent), 0.95f)});
            // Secondary pink glow bar
            ui.rects.push_back({x - 25.0f * scale, barY - 1.0f * scale, 1.5f * scale,
                                barH + 2.0f * scale, glm::vec4(glm::vec3(uiPink), 0.60f * pulse)});

            // Background highlight band behind active item
            const float bandAlpha = 0.04f + 0.03f * pulse;
            ui.rects.push_back({x - 28.0f * scale, y - 8.0f * scale, 360.0f * scale,
                                itemSize + 16.0f * scale,
                                glm::vec4(glm::vec3(uiAccent), bandAlpha)});

            std::string label = items[i];
            float itemJitter = 0.0f;
            if (isGlitching) {
                itemJitter = std::sin(time_ * 90.0f + static_cast<float>(i) * 2.0f) * 3.0f *
                             intensity * scale;
                // Chromatic split on selected item text
                ui.texts.push_back(makeText(label, x + 10.0f * scale + itemJitter - 2.5f * scale, y,
                                            itemSize, glm::vec4(1.0f, 0.12f, 0.45f, 0.55f),
                                            renderer::TextAlign::Left, true, 0.5f));
                ui.texts.push_back(makeText(label, x + 10.0f * scale + itemJitter + 2.5f * scale, y,
                                            itemSize, glm::vec4(0.0f, 0.88f, 1.00f, 0.55f),
                                            renderer::TextAlign::Left, true, 0.5f));
            }

            // Blinking cursor
            const bool cursorBlink = std::fmod(time_ * 2.8f, 1.0f) < 0.65f;
            if (cursorBlink) {
                label += " _";
            }

            const float activeGlow = 0.55f + 0.30f * pulse;
            ui.texts.push_back(makeText(label, x + 10.0f * scale + itemJitter, y, itemSize,
                                        uiAccent, renderer::TextAlign::Left, true, activeGlow,
                                        0.5f * scale));
        } else {
            // Inactive items get a subtle chromatic micro-drift
            const float microDrift =
                std::sin(time_ * 1.5f + static_cast<float>(i) * 1.1f) * 0.5f * scale;
            ui.texts.push_back(makeText(items[i], x + microDrift, y, itemSize,
                                        glm::vec4(0.0f, 0.80f, 1.00f, 0.06f),
                                        renderer::TextAlign::Left, false, 0.0f));
            ui.texts.push_back(
                makeText(items[i], x, y, itemSize, uiDim, renderer::TextAlign::Left, false, 0.0f));
        }

        hits_.push_back({x - 28.0f * scale, y - 14.0f * scale, 360.0f * scale, itemSize * 1.5f, i});
    }

    // 3. Stats section (without the unnecessary top blue bar)
    const float statsY = h * 0.88f;
    ui.texts.push_back(makeText("BEST DEPTH", x, statsY + 12.0f * scale, 11.0f * scale, uiDim,
                                renderer::TextAlign::Left, false, 0.0f, 2.4f * scale));
    ui.texts.push_back(makeText(std::to_string(static_cast<int>(session_->bestDepth())) + " M", x,
                                statsY + 32.0f * scale, 21.0f * scale, uiWhite,
                                renderer::TextAlign::Left, true));
}

void Application::buildPlayMenu(renderer::UiFrame &ui, float w, float h, float scale) {
    ui.rects.push_back({0.0f, 0.0f, w, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.48f)});

    const float cx = w * 0.5f;
    const float titleSize = 48.0f * scale;
    const float titleY = h * 0.24f;

    // --- Glitch system (shared timing with home, offset so they don't sync) ---
    const float cycle1 = std::fmod(time_ + 0.9f, 4.1f);
    const float cycle2 = std::fmod(time_ + 2.3f, 5.7f);
    const int glitchLevel = (cycle1 < 0.18f ? 2 : 0) + (cycle2 < 0.10f ? 1 : 0);
    const bool isGlitching = glitchLevel > 0;
    const float intensity = std::min(static_cast<float>(glitchLevel) / 2.0f, 1.0f);

    // --- "PLAY" title with glitch ---
    std::string titleStr = "PLAY";
    float titleJX = 0.0f;
    float titleJY = 0.0f;

    if (isGlitching) {
        titleJX = std::sin(time_ * 75.0f) * (3.0f + 4.0f * intensity) * scale;
        titleJY = std::cos(time_ * 55.0f) * (1.5f + 2.0f * intensity) * scale;

        // Character corruption
        const char glyphs[] = "0137_#@!<>|";
        const int glyphCount = sizeof(glyphs) - 1;
        const int seed = static_cast<int>(time_ * 40.0f);
        const int idx = ((seed * 7) % 4 + 4) % 4;
        const int gIdx = ((seed * 11 + 3) % glyphCount + glyphCount) % glyphCount;
        titleStr[idx] = glyphs[gIdx];

        // Chromatic split
        const float splitX = (3.5f + 3.5f * intensity) * scale;
        ui.texts.push_back(makeText(titleStr, cx + titleJX - splitX,
                                    titleY + titleJY + 1.0f * scale, titleSize,
                                    glm::vec4(1.0f, 0.08f, 0.40f, 0.50f + 0.25f * intensity),
                                    renderer::TextAlign::Center, true, 0.7f, 4.0f * scale));
        ui.texts.push_back(makeText(titleStr, cx + titleJX + splitX,
                                    titleY + titleJY - 1.0f * scale, titleSize,
                                    glm::vec4(0.0f, 0.88f, 1.00f, 0.50f + 0.25f * intensity),
                                    renderer::TextAlign::Center, true, 0.7f, 4.0f * scale));

        // Glitch slices across title
        for (int s = 0; s < 2; ++s) {
            const float phase = time_ * (38.0f + static_cast<float>(s) * 15.0f);
            const float frac =
                std::fmod(std::abs(std::sin(phase + static_cast<float>(s) * 2.1f)), 1.0f);
            const float sliceY = titleY + frac * titleSize;
            const float sliceW = (180.0f + 200.0f * std::abs(std::cos(phase * 0.6f))) * scale;
            const float offsetX =
                cx - sliceW * 0.5f + std::sin(phase * 1.2f) * 20.0f * scale * intensity;
            const bool cyan = (s % 2 == 0);
            ui.rects.push_back({offsetX, sliceY, sliceW, (1.5f + 1.5f * intensity) * scale,
                                cyan ? glm::vec4(0.0f, 0.92f, 1.0f, 0.40f + 0.20f * intensity)
                                     : glm::vec4(1.0f, 0.12f, 0.50f, 0.30f + 0.20f * intensity)});
        }
    } else {
        // Ambient chromatic drift
        const float breathe = 0.6f + 0.4f * std::sin(time_ * 1.3f);
        const float drift = std::sin(time_ * 2.0f) * 1.5f * breathe * scale;
        ui.texts.push_back(makeText(titleStr, cx - drift, titleY + 0.4f * scale, titleSize,
                                    glm::vec4(1.0f, 0.12f, 0.45f, 0.15f + 0.10f * breathe),
                                    renderer::TextAlign::Center, true, 0.2f, 4.0f * scale));
        ui.texts.push_back(makeText(titleStr, cx + drift, titleY - 0.4f * scale, titleSize,
                                    glm::vec4(0.0f, 0.85f, 1.00f, 0.15f + 0.10f * breathe),
                                    renderer::TextAlign::Center, true, 0.2f, 4.0f * scale));

        // Faint moving scanline
        const float scanY = titleY + std::fmod(time_ * 15.0f, titleSize * 1.2f);
        if (scanY < titleY + titleSize) {
            ui.rects.push_back({cx - 180.0f * scale, scanY, 360.0f * scale, 1.0f * scale,
                                glm::vec4(0.0f, 0.90f, 1.0f, 0.06f + 0.04f * breathe)});
        }
    }

    // Main title
    const float titleGlow = 0.40f + 0.25f * std::sin(time_ * 2.8f);
    ui.texts.push_back(makeText(titleStr, cx + titleJX, titleY + titleJY, titleSize, uiWhite,
                                renderer::TextAlign::Center, true, titleGlow, 4.0f * scale));

    // Decorative line under the title
    const float lineW = 120.0f * scale;
    const float lineY = titleY + titleSize + 10.0f * scale;
    const float linePulse = 0.4f + 0.3f * std::sin(time_ * 4.0f);
    ui.rects.push_back(
        {cx - lineW * 0.5f, lineY, lineW, 1.5f * scale, glm::vec4(glm::vec3(uiAccent), linePulse)});

    // --- Menu items with animated selection ---
    const std::string items[3] = {"START RUN", "CUSTOMIZE", "BACK"};
    const float itemSize = 25.0f * scale;
    const float firstY = h * 0.46f;
    const float rowHeight = 58.0f * scale;
    const float bandWidth = 380.0f * (itemSize / 28.0f);

    for (int i = 0; i < 3; ++i) {
        const bool active = i == playIndex_;
        const float y = firstY + static_cast<float>(i) * rowHeight;

        if (active) {
            const float pulse = 0.5f + 0.5f * std::sin(time_ * 6.0f);

            // Background highlight band
            const float bandAlpha = 0.04f + 0.03f * pulse;
            ui.rects.push_back({cx - bandWidth * 0.5f, y - 8.0f * scale, bandWidth,
                                itemSize + 16.0f * scale,
                                glm::vec4(glm::vec3(uiAccent), bandAlpha)});

            // Accent underline that pulses
            const float ulW = 160.0f * scale;
            ui.rects.push_back({cx - ulW * 0.5f, y + itemSize + 4.0f * scale, ulW, 2.0f * scale,
                                glm::vec4(glm::vec3(uiAccent), 0.60f + 0.30f * pulse)});

            // Side bracket bars
            const float bracketH = itemSize * (0.5f + 0.25f * pulse);
            const float bracketY = y + (itemSize - bracketH) * 0.5f;
            ui.rects.push_back({cx - bandWidth * 0.5f + 8.0f * scale, bracketY, 3.0f * scale,
                                bracketH, glm::vec4(glm::vec3(uiAccent), 0.80f)});
            ui.rects.push_back({cx + bandWidth * 0.5f - 11.0f * scale, bracketY, 3.0f * scale,
                                bracketH, glm::vec4(glm::vec3(uiAccent), 0.80f)});

            std::string label = items[i];
            float itemJitter = 0.0f;

            if (isGlitching) {
                itemJitter = std::sin(time_ * 85.0f + static_cast<float>(i) * 2.0f) * 2.5f *
                             intensity * scale;
                ui.texts.push_back(makeText(label, cx + itemJitter - 2.0f * scale, y, itemSize,
                                            glm::vec4(1.0f, 0.12f, 0.45f, 0.50f),
                                            renderer::TextAlign::Center, true, 0.4f));
                ui.texts.push_back(makeText(label, cx + itemJitter + 2.0f * scale, y, itemSize,
                                            glm::vec4(0.0f, 0.88f, 1.00f, 0.50f),
                                            renderer::TextAlign::Center, true, 0.4f));
            }

            // Blinking cursor
            const bool cursorBlink = std::fmod(time_ * 2.8f, 1.0f) < 0.65f;
            if (cursorBlink) {
                label += " _";
            }

            const float activeGlow = 0.50f + 0.30f * pulse;
            ui.texts.push_back(makeText(label, cx + itemJitter, y, itemSize, uiAccent,
                                        renderer::TextAlign::Center, true, activeGlow));
        } else {
            // Inactive items: subtle chromatic micro-drift
            const float microDrift =
                std::sin(time_ * 1.4f + static_cast<float>(i) * 1.3f) * 0.5f * scale;
            ui.texts.push_back(makeText(items[i], cx + microDrift, y, itemSize,
                                        glm::vec4(0.0f, 0.80f, 1.00f, 0.05f),
                                        renderer::TextAlign::Center, false, 0.0f));
            ui.texts.push_back(makeText(items[i], cx, y, itemSize, uiDim,
                                        renderer::TextAlign::Center, false, 0.0f));
        }

        hits_.push_back(
            {cx - bandWidth * 0.5f, y - itemSize * 0.35f, bandWidth, itemSize * 1.6f, i});
    }
}

void Application::buildCustomize(renderer::UiFrame &ui, float w, float h, float scale) {
    ui.rects.push_back({0.0f, 0.0f, w, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.16f)});

    const float panelX = 22.0f * scale;
    const float panelY = h * 0.06f;
    const float panelWidth = std::min(w * 0.46f, 500.0f * scale);
    const float panelHeight = h * 0.88f;
    ui.rects.push_back({panelX, panelY, panelWidth, panelHeight, panelFill});
    ui.rects.push_back(
        {panelX, panelY, panelWidth, 2.0f * scale, glm::vec4(glm::vec3(uiAccent), 0.62f)});

    ui.texts.push_back(makeText("CUSTOMIZE", panelX + 24.0f * scale, panelY + 26.0f * scale,
                                26.0f * scale, uiWhite, renderer::TextAlign::Left, true, 0.28f,
                                1.4f * scale));
    ui.texts.push_back(makeText("FAMILIES, VARIANTS & PALETTE THEME", panelX + 24.0f * scale,
                                panelY + 52.0f * scale, 10.5f * scale, uiDim,
                                renderer::TextAlign::Left, false, 0.0f, 1.1f * scale));

    const game::RotorFamily families[] = {game::RotorFamily::Default, game::RotorFamily::Wedge,
                                          game::RotorFamily::Grid};
    const std::string variants[] = {game::defaultVariantName(settings_.rotors.defaultVariant),
                                    game::wedgeVariantName(settings_.rotors.wedgeVariant),
                                    game::gridVariantName(settings_.rotors.gridVariant)};
    const bool enabled[] = {settings_.rotors.defaultEnabled, settings_.rotors.wedgeEnabled,
                            settings_.rotors.gridEnabled};

    const float firstY = panelY + 84.0f * scale;
    const float cardHeight = 84.0f * scale;

    // 1. Rotor Family Cards
    for (int i = 0; i < 3; ++i) {
        const bool active = i == customizeIndex_;
        const float y = firstY + static_cast<float>(i) * cardHeight;
        if (active) {
            ui.rects.push_back({panelX + 8.0f * scale, y - 4.0f * scale, panelWidth - 16.0f * scale,
                                78.0f * scale, glm::vec4(glm::vec3(uiAccent), 0.08f)});
        }
        const glm::vec4 color = active ? uiAccent : uiDim;

        // Family Name
        ui.texts.push_back(makeText(game::familyName(families[i]), panelX + 20.0f * scale,
                                    y + 2.0f * scale, 13.5f * scale, color,
                                    renderer::TextAlign::Left, active, active ? 0.25f : 0.0f));

        // Toggle Pill
        const float pillW = 76.0f * scale;
        const float pillH = 20.0f * scale;
        const float pillX = panelX + panelWidth - pillW - 18.0f * scale;
        const float pillY = y - 1.0f * scale;
        ui.rects.push_back({pillX, pillY, pillW, pillH,
                            enabled[i] ? glm::vec4(glm::vec3(uiAccent), 0.18f)
                                       : glm::vec4(0.1f, 0.1f, 0.1f, 0.35f)});
        ui.texts.push_back(makeText(
            enabled[i] ? "ENABLED" : "DISABLED", pillX + pillW * 0.5f, pillY + 3.0f * scale,
            9.5f * scale, enabled[i] ? uiAccent : uiDim, renderer::TextAlign::Center, true));
        hits_.push_back({pillX, pillY, pillW, pillH, (i + 1) * 10 + 2});

        // Variant selector box
        const float variantY = y + 28.0f * scale;
        const float boxW = panelWidth - 36.0f * scale;
        const float boxH = 34.0f * scale;
        ui.rects.push_back({panelX + 18.0f * scale, variantY, boxW, boxH,
                            glm::vec4(glm::vec3(color), active ? 0.10f : 0.04f)});

        // Arrow Left button
        const float arrowW = 32.0f * scale;
        ui.texts.push_back(makeText("<", panelX + 32.0f * scale, variantY + 6.0f * scale,
                                    13.0f * scale, active ? uiAccent : uiDim,
                                    renderer::TextAlign::Center, true));
        hits_.push_back({panelX + 18.0f * scale, variantY, arrowW, boxH, (i + 1) * 10});

        // Center variant text
        ui.texts.push_back(makeText(variants[i], panelX + panelWidth * 0.5f,
                                    variantY + 7.0f * scale, 11.5f * scale, color,
                                    renderer::TextAlign::Center, active, active ? 0.20f : 0.0f));

        // Arrow Right button
        ui.texts.push_back(makeText(">", panelX + panelWidth - 32.0f * scale,
                                    variantY + 6.0f * scale, 13.0f * scale,
                                    active ? uiAccent : uiDim, renderer::TextAlign::Center, true));
        hits_.push_back({panelX + panelWidth - 18.0f * scale - arrowW, variantY, arrowW, boxH,
                         (i + 1) * 10 + 1});

        // Base card click (focus)
        hits_.push_back({panelX + 8.0f * scale, y - 4.0f * scale, panelWidth - 16.0f * scale,
                         78.0f * scale, i});
    }

    // 2. Color Theme Card (Row 3)
    {
        const int i = 3;
        const bool active = customizeIndex_ == i;
        const float y = firstY + 3.0f * cardHeight;
        if (active) {
            ui.rects.push_back({panelX + 8.0f * scale, y - 4.0f * scale, panelWidth - 16.0f * scale,
                                78.0f * scale, glm::vec4(glm::vec3(uiAccent), 0.08f)});
        }
        const glm::vec4 color = active ? uiAccent : uiDim;

        ui.texts.push_back(makeText("COLOR PALETTE THEME", panelX + 20.0f * scale, y + 2.0f * scale,
                                    13.5f * scale, color, renderer::TextAlign::Left, active,
                                    active ? 0.25f : 0.0f));

        const float variantY = y + 28.0f * scale;
        const float boxW = panelWidth - 36.0f * scale;
        const float boxH = 34.0f * scale;
        ui.rects.push_back({panelX + 18.0f * scale, variantY, boxW, boxH,
                            glm::vec4(glm::vec3(color), active ? 0.10f : 0.04f)});

        const float arrowW = 32.0f * scale;
        ui.texts.push_back(makeText("<", panelX + 32.0f * scale, variantY + 6.0f * scale,
                                    13.0f * scale, active ? uiAccent : uiDim,
                                    renderer::TextAlign::Center, true));
        hits_.push_back({panelX + 18.0f * scale, variantY, arrowW, boxH, 40});

        ui.texts.push_back(makeText(game::paletteThemeName(settings_.rotors.theme),
                                    panelX + panelWidth * 0.5f, variantY + 7.0f * scale,
                                    11.5f * scale, color, renderer::TextAlign::Center, active,
                                    active ? 0.20f : 0.0f));

        ui.texts.push_back(makeText(">", panelX + panelWidth - 32.0f * scale,
                                    variantY + 6.0f * scale, 13.0f * scale,
                                    active ? uiAccent : uiDim, renderer::TextAlign::Center, true));
        hits_.push_back({panelX + panelWidth - 18.0f * scale - arrowW, variantY, arrowW, boxH, 41});

        hits_.push_back({panelX + 8.0f * scale, y - 4.0f * scale, panelWidth - 16.0f * scale,
                         78.0f * scale, i});
    }

    // 3. Reset Defaults Button (Row 4)
    const float resetY = firstY + 4.0f * cardHeight + 6.0f * scale;
    const bool resetActive = customizeIndex_ == 4;
    ui.rects.push_back({panelX + 18.0f * scale, resetY - 4.0f * scale, panelWidth - 36.0f * scale,
                        28.0f * scale,
                        resetActive ? glm::vec4(glm::vec3(uiAccent), 0.12f)
                                    : glm::vec4(0.08f, 0.08f, 0.08f, 0.25f)});
    ui.texts.push_back(makeText("RESET TO DEFAULTS", panelX + panelWidth * 0.5f,
                                resetY + 2.0f * scale, 12.0f * scale,
                                resetActive ? uiAccent : uiDim, renderer::TextAlign::Center,
                                resetActive, resetActive ? 0.20f : 0.0f));
    hits_.push_back({panelX + 18.0f * scale, resetY - 4.0f * scale, panelWidth - 36.0f * scale,
                     28.0f * scale, 4});

    // 4. Back Button (Row 5)
    const float backY = resetY + 36.0f * scale;
    const bool backActive = customizeIndex_ == 5;
    ui.texts.push_back(makeText("BACK", panelX + 22.0f * scale, backY, 13.5f * scale,
                                backActive ? uiAccent : uiDim, renderer::TextAlign::Left,
                                backActive, backActive ? 0.25f : 0.0f));
    hits_.push_back({panelX + 8.0f * scale, backY - 6.0f * scale, panelWidth - 16.0f * scale,
                     26.0f * scale, 5});

    // 5. Status / Message Line
    if (!customizeMessage_.empty()) {
        ui.texts.push_back(makeText(customizeMessage_, panelX + 22.0f * scale,
                                    panelY + panelHeight - 32.0f * scale, 9.5f * scale, uiPink,
                                    renderer::TextAlign::Left, true));
    } else {
        ui.texts.push_back(makeText("UP/DOWN SELECT   LEFT/RIGHT VARIANT / THEME   ENTER TOGGLE",
                                    panelX + 22.0f * scale, panelY + panelHeight - 32.0f * scale,
                                    8.5f * scale, uiDim, renderer::TextAlign::Left, false, 0.0f,
                                    0.45f * scale));
    }

    // Right-side 3D Viewport badge
    ui.texts.push_back(makeText("ROTATING 3D PREVIEW", w * 0.74f, panelY + 26.0f * scale,
                                11.0f * scale, glm::vec4(glm::vec3(uiAccent), 0.5f),
                                renderer::TextAlign::Center, true));
}

void Application::buildSettings(renderer::UiFrame &ui, float w, float h, float scale) {
    ui.rects.push_back({0.0f, 0.0f, w, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.68f)});

    ui.texts.push_back(makeText("SETTINGS", w * 0.5f, h * 0.13f, 40.0f * scale, uiWhite,
                                renderer::TextAlign::Center, true, 0.3f, 3.0f * scale));

    constexpr int rowCount = 7;
    const float rowHeight = 50.0f * scale;
    const float panelWidth = static_cast<float>(std::min(w * 0.82f, 900.0f * scale));
    const float panelX = (w - panelWidth) * 0.5f;
    const float panelY = h * 0.23f;
    const float panelHeight = rowHeight * static_cast<float>(rowCount) + 36.0f * scale;

    ui.rects.push_back({panelX, panelY, panelWidth, panelHeight, panelFill});
    ui.rects.push_back(
        {panelX, panelY, panelWidth, 2.0f * scale, glm::vec4(glm::vec3(uiAccent), 0.55f)});

    const std::string labels[rowCount] = {
        "MOUSE SENSITIVITY", "CAMERA MOTION", "MASTER VOLUME", "FULLSCREEN", "V-SYNC",
        "RESTORE DEFAULTS",  "BACK"};
    const std::string values[rowCount] = {sensitivityText(settings_.mouseSensitivity),
                                          percentText(settings_.cameraMotion),
                                          percentText(settings_.volume),
                                          settings_.fullscreen ? "ON" : "OFF",
                                          settings_.vsync ? "ON" : "OFF",
                                          "",
                                          ""};

    const float textSize = 18.0f * scale;
    for (int i = 0; i < rowCount; ++i) {
        const bool active = i == settingsIndex_;
        const float y = panelY + 18.0f * scale + static_cast<float>(i) * rowHeight;

        if (active) {
            ui.rects.push_back({panelX + 8.0f * scale, y - 8.0f * scale, panelWidth - 16.0f * scale,
                                rowHeight - 12.0f * scale, glm::vec4(glm::vec3(uiAccent), 0.07f)});
        }

        const glm::vec4 color = active ? uiAccent : uiDim;
        ui.texts.push_back(makeText(labels[i], panelX + 28.0f * scale, y, textSize, color,
                                    renderer::TextAlign::Left, active, active ? 0.3f : 0.0f));
        if (!values[i].empty()) {
            ui.texts.push_back(makeText(values[i], panelX + panelWidth - 28.0f * scale, y, textSize,
                                        color, renderer::TextAlign::Right, active,
                                        active ? 0.3f : 0.0f));
        }
        hits_.push_back({panelX, y - 10.0f * scale, panelWidth, rowHeight - 8.0f * scale, i});
    }
}

void Application::buildPause(renderer::UiFrame &ui, float w, float h, float scale) {
    ui.rects.push_back({0.0f, 0.0f, w, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.62f)});

    ui.texts.push_back(makeText("PAUSED", w * 0.5f, h * 0.26f, 54.0f * scale, uiWhite,
                                renderer::TextAlign::Center, true, 0.4f, 6.0f * scale));

    const std::string items[3] = {"RESUME", "SETTINGS", "MAIN MENU"};
    addMenu(ui, w, h * 0.46f, 54.0f * scale, 25.0f * scale, items, 3, pauseIndex_);
}

void Application::buildGameOver(renderer::UiFrame &ui, float w, float h, float scale) {
    ui.rects.push_back({0.0f, 0.0f, w, h, glm::vec4(0.0f, 0.0f, 0.0f, 0.58f)});

    const bool newBest = session_->isNewBest();
    ui.texts.push_back(makeText(newBest ? "NEW BEST" : "RUN OVER", w * 0.5f, h * 0.14f,
                                18.0f * scale, newBest ? uiPink : uiWhite,
                                renderer::TextAlign::Center, true, 0.5f, 6.0f * scale));

    ui.texts.push_back(makeText(std::to_string(static_cast<int>(session_->depth())) + " M",
                                w * 0.5f, h * 0.24f, 82.0f * scale, uiWhite,
                                renderer::TextAlign::Center, true, 0.25f));

    ui.texts.push_back(makeText(
        "BEST  " + std::to_string(static_cast<int>(session_->bestDepth())) + " M", w * 0.5f,
        h * 0.24f + 112.0f * scale, 16.0f * scale, glm::vec4(glm::vec3(uiDim), 0.8f),
        renderer::TextAlign::Center, false, 0.0f, 3.0f * scale));

    const std::string items[2] = {"RETRY", "MAIN MENU"};
    addMenu(ui, w, h * 0.64f, 50.0f * scale, 24.0f * scale, items, 2, overIndex_);
}

void Application::updateTitle() {
    std::string title = "Overloaded";
    if (screen_ == Screen::Playing || screen_ == Screen::Paused) {
        title += "  |  Depth " + std::to_string(static_cast<int>(session_->depth())) +
                 " m  |  Best " + std::to_string(static_cast<int>(session_->bestDepth())) + " m";
    }
    window_.setTitle(title);
}

int Application::run() {
    using platform::Key;

    double last = window_.timeSeconds();
    while (!window_.shouldClose()) {
        window_.input().beginFrame();
        window_.pollEvents();

        platform::Input &input = window_.input();
        if (input.wasPressed(Key::F11)) {
            settings_.fullscreen = !window_.isFullscreen();
            window_.setFullscreen(settings_.fullscreen);
            saveSettings();
        }

        const double now = window_.timeSeconds();
        const float dt = std::clamp(static_cast<float>(now - last), 0.0f, maxFrameTime);
        last = now;
        time_ += dt;
        screenTime_ += dt;

        update(dt);

        int width = 1;
        int height = 1;
        window_.framebufferSize(width, height);
        renderer::RenderScene scene = buildScene(dt);
        buildUi(scene.ui, width, height);

        titleTimer_ += dt;
        if (titleTimer_ > 0.25f) {
            titleTimer_ = 0.0f;
            updateTitle();
        }

        renderer_->render(scene);
        window_.swapBuffers();
    }

    saveBestScore();
    saveSettings();
    return 0;
}

} // namespace overloaded::core
