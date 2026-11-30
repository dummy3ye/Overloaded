#pragma once

#include <deque>
#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "audio/AudioEngine.hpp"
#include "core/Backdrop.hpp"
#include "core/Settings.hpp"
#include "game/GameSession.hpp"
#include "platform/Window.hpp"
#include "renderer/Camera.hpp"
#include "renderer/RenderScene.hpp"
#include "renderer/Renderer.hpp"
#include "renderer/UiFrame.hpp"

namespace overloaded::core {

// Owns the application loop and screen flow.
class Application {
  public:
    Application();
    ~Application();

    Application(const Application &) = delete;
    Application &operator=(const Application &) = delete;

    int run();

  private:
    enum class Screen { Home, PlayMenu, Customize, Settings, Playing, Paused, GameOver };

    struct HitArea {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        int index = 0;
    };

    void update(float dt);
    void updateHome(float dt);
    void updatePlayMenu(float dt);
    void updateCustomize(float dt);
    void updateSettings(float dt);
    void updatePlaying(float dt);
    void updatePaused(float dt);
    void updateGameOver(float dt);

    // Menu plumbing shared by every screen: keyboard selection, mouse hover
    // and click against last frame's layout, confirm and back keys.
    void navigate(int &index, int count);
    int itemAt(const glm::vec2 &point) const;
    int hoveredItem() const;
    int clickedItem() const;
    const HitArea *hitArea(int index) const;
    void updatePointer();
    bool confirmPressed();
    bool backPressed();

    void setScreen(Screen screen);
    void startRun();
    void refreshCustomizePreview();
    void applySettings();
    void saveSettings() const;

    game::PlayerInput gatherPlayerInput();
    renderer::RenderScene buildScene(float dt);
    void buildUi(renderer::UiFrame &ui, int width, int height);
    void buildHome(renderer::UiFrame &ui, float w, float h, float scale);
    void buildPlayMenu(renderer::UiFrame &ui, float w, float h, float scale);
    void buildCustomize(renderer::UiFrame &ui, float w, float h, float scale);
    void buildSettings(renderer::UiFrame &ui, float w, float h, float scale);
    void buildPause(renderer::UiFrame &ui, float w, float h, float scale);
    void buildGameOver(renderer::UiFrame &ui, float w, float h, float scale);
    void addMenu(renderer::UiFrame &ui, float w, float firstY, float rowHeight, float size,
                 const std::string *labels, int count, int selected);

    void loadBestScore();
    void saveBestScore() const;
    void updateTitle();

    Settings settings_;
    platform::Window window_;
    std::unique_ptr<renderer::Renderer> renderer_;
    audio::AudioEngine audio_;
    std::unique_ptr<game::GameSession> session_;
    std::deque<game::Obstacle> previewObstacles_;
    Backdrop backdrop_;
    renderer::Camera camera_;

    Screen screen_ = Screen::Home;
    Screen settingsReturn_ = Screen::Home;
    Screen hitsScreen_ = Screen::Home;
    int homeIndex_ = 0;
    int playIndex_ = 0;
    int customizeIndex_ = 0;
    int settingsIndex_ = 0;
    int pauseIndex_ = 0;
    int overIndex_ = 0;
    std::vector<HitArea> hits_;
    glm::vec2 pointer_{0.0f};

    float time_ = 0.0f;
    float roll_ = 0.0f;
    float titleTimer_ = 0.0f;
    float screenTime_ = 0.0f;
    float repeatTimer_ = 0.0f;
    int repeatDirection_ = 0;
    bool repeatFired_ = false;
    float customizeMessageTimer_ = 0.0f;
    std::string customizeMessage_;
    // Space confirms menus and dives in game; ignore a still held Space until
    // it is released so starting a run does not immediately dive.
    bool suppressDive_ = false;
};

} // namespace overloaded::core
