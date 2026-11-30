#pragma once

#include <array>

#include <glm/glm.hpp>

namespace overloaded::platform {

enum class Key {
    W,
    A,
    S,
    D,
    Up,
    Down,
    Left,
    Right,
    Space,
    LeftShift,
    LeftControl,
    Escape,
    Enter,
    R,
    F11,
    Count
};

class Input {
  public:
    // Call once per frame before polling events.
    void beginFrame();

    bool isDown(Key key) const {
        return down_[index(key)];
    }
    bool wasPressed(Key key) const {
        return pressed_[index(key)];
    }
    glm::vec2 mouseDelta() const {
        return mouseDelta_;
    }

    // Absolute cursor position in window coordinates, for menu hit testing.
    glm::vec2 mousePosition() const {
        return mousePosition_;
    }
    bool mouseDown() const {
        return mouseDown_;
    }
    bool mousePressed() const {
        return mousePressed_;
    }

    // Fed by the window callbacks. glfwKey and action are raw GLFW values.
    void onKey(int glfwKey, int glfwAction);
    void onMouseMove(double x, double y);
    void onMouseButton(int glfwButton, int glfwAction);
    void resetMouseTracking() {
        hasLastMouse_ = false;
    }

  private:
    static constexpr std::size_t index(Key key) {
        return static_cast<std::size_t>(key);
    }

    std::array<bool, static_cast<std::size_t>(Key::Count)> down_{};
    std::array<bool, static_cast<std::size_t>(Key::Count)> pressed_{};
    glm::vec2 mouseDelta_{0.0f};
    glm::vec2 mousePosition_{0.0f};
    glm::dvec2 lastMouse_{0.0};
    bool hasLastMouse_ = false;
    bool mouseDown_ = false;
    bool mousePressed_ = false;
};

} // namespace overloaded::platform
