#include "platform/Input.hpp"

#include <GLFW/glfw3.h>

namespace overloaded::platform {

namespace {

bool translateKey(int glfwKey, Key &out) {
    switch (glfwKey) {
    case GLFW_KEY_W:
        out = Key::W;
        return true;
    case GLFW_KEY_A:
        out = Key::A;
        return true;
    case GLFW_KEY_S:
        out = Key::S;
        return true;
    case GLFW_KEY_D:
        out = Key::D;
        return true;
    case GLFW_KEY_UP:
        out = Key::Up;
        return true;
    case GLFW_KEY_DOWN:
        out = Key::Down;
        return true;
    case GLFW_KEY_LEFT:
        out = Key::Left;
        return true;
    case GLFW_KEY_RIGHT:
        out = Key::Right;
        return true;
    case GLFW_KEY_SPACE:
        out = Key::Space;
        return true;
    case GLFW_KEY_LEFT_SHIFT:
        out = Key::LeftShift;
        return true;
    case GLFW_KEY_LEFT_CONTROL:
        out = Key::LeftControl;
        return true;
    case GLFW_KEY_ESCAPE:
        out = Key::Escape;
        return true;
    case GLFW_KEY_ENTER:
        out = Key::Enter;
        return true;
    case GLFW_KEY_R:
        out = Key::R;
        return true;
    case GLFW_KEY_F11:
        out = Key::F11;
        return true;
    default:
        return false;
    }
}

} // namespace

void Input::beginFrame() {
    pressed_.fill(false);
    mouseDelta_ = glm::vec2(0.0f);
    mousePressed_ = false;
}

void Input::onKey(int glfwKey, int glfwAction) {
    Key key;
    if (!translateKey(glfwKey, key)) return;
    if (glfwAction == GLFW_PRESS) {
        down_[index(key)] = true;
        pressed_[index(key)] = true;
    } else if (glfwAction == GLFW_RELEASE) {
        down_[index(key)] = false;
    }
}

void Input::onMouseMove(double x, double y) {
    if (hasLastMouse_) {
        mouseDelta_.x += static_cast<float>(x - lastMouse_.x);
        mouseDelta_.y += static_cast<float>(y - lastMouse_.y);
    }
    lastMouse_ = {x, y};
    mousePosition_ = {static_cast<float>(x), static_cast<float>(y)};
    hasLastMouse_ = true;
}

void Input::onMouseButton(int glfwButton, int glfwAction) {
    if (glfwButton != GLFW_MOUSE_BUTTON_LEFT) return;
    if (glfwAction == GLFW_PRESS) {
        mouseDown_ = true;
        mousePressed_ = true;
    } else if (glfwAction == GLFW_RELEASE) {
        mouseDown_ = false;
    }
}

} // namespace overloaded::platform
