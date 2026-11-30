#pragma once

#include <functional>
#include <string>
#include <utility>

#include "platform/Input.hpp"

struct GLFWwindow;

namespace overloaded::platform {

class Window {
public:
    struct Config {
        int width = 1280;
        int height = 720;
        std::string title = "Overloaded";
        bool vsync = true;
        bool fullscreen = false;
    };

    explicit Window(const Config& config);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void requestClose();
    void pollEvents();
    void swapBuffers();
    void setTitle(const std::string& title);
    void framebufferSize(int& width, int& height) const;
    double timeSeconds() const;
    void toggleFullscreen();
    void setCursorCaptured(bool captured);

    Input& input() { return input_; }
    void setResizeCallback(std::function<void(int, int)> callback) { resizeCallback_ = std::move(callback); }

private:
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void cursorCallback(GLFWwindow* window, double x, double y);
    static void framebufferCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* handle_ = nullptr;
    Input input_;
    std::function<void(int, int)> resizeCallback_;
    bool fullscreen_ = false;
    int windowedX_ = 100, windowedY_ = 100, windowedW_ = 1280, windowedH_ = 720;
};

}  // namespace overloaded::platform
