#include "platform/Window.hpp"

#include <GLFW/glfw3.h>

#include <stdexcept>

#include "renderer/GlFunctions.hpp"
#include "utils/Logger.hpp"

namespace overloaded::platform {

namespace {

int glfwUsers = 0;

void errorCallback(int code, const char *description) {
    OV_LOG_ERROR("GLFW error %d: %s", code, description);
}

void *loadGlSymbol(const char *name) {
    return reinterpret_cast<void *>(glfwGetProcAddress(name));
}

} // namespace

Window::Window(const Config &config) {
    if (glfwUsers == 0) {
        glfwSetErrorCallback(errorCallback);
        if (!glfwInit()) throw std::runtime_error("Failed to initialize GLFW");
    }
    ++glfwUsers;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    handle_ = glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
    if (!handle_) {
        if (--glfwUsers == 0) glfwTerminate();
        throw std::runtime_error("Failed to create a window with an OpenGL 3.3 core context");
    }
    windowedW_ = config.width;
    windowedH_ = config.height;

    glfwMakeContextCurrent(handle_);
    glfwSwapInterval(config.vsync ? 1 : 0);
    vsync_ = config.vsync;
    renderer::gl::loadFunctions(loadGlSymbol);

    glfwSetWindowUserPointer(handle_, this);
    glfwSetKeyCallback(handle_, keyCallback);
    glfwSetCursorPosCallback(handle_, cursorCallback);
    glfwSetMouseButtonCallback(handle_, mouseButtonCallback);
    glfwSetFramebufferSizeCallback(handle_, framebufferCallback);

    setCursorCaptured(true);
    if (config.fullscreen) toggleFullscreen();
}

Window::~Window() {
    if (handle_) glfwDestroyWindow(handle_);
    if (--glfwUsers == 0) glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(handle_) != 0;
}
void Window::requestClose() {
    glfwSetWindowShouldClose(handle_, GLFW_TRUE);
}
void Window::pollEvents() {
    glfwPollEvents();
}
void Window::swapBuffers() {
    glfwSwapBuffers(handle_);
}
void Window::setTitle(const std::string &title) {
    glfwSetWindowTitle(handle_, title.c_str());
}
double Window::timeSeconds() const {
    return glfwGetTime();
}

void Window::framebufferSize(int &width, int &height) const {
    glfwGetFramebufferSize(handle_, &width, &height);
}

void Window::windowSize(int &width, int &height) const {
    glfwGetWindowSize(handle_, &width, &height);
}

void Window::setVsync(bool enabled) {
    glfwSwapInterval(enabled ? 1 : 0);
    vsync_ = enabled;
}

void Window::setCursorCaptured(bool captured) {
    glfwSetInputMode(handle_, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (captured && glfwRawMouseMotionSupported()) {
        glfwSetInputMode(handle_, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    input_.resetMouseTracking();
}

void Window::toggleFullscreen() {
    setFullscreen(!fullscreen_);
}

void Window::setFullscreen(bool enabled) {
    if (enabled == fullscreen_) return;
    if (enabled) {
        glfwGetWindowPos(handle_, &windowedX_, &windowedY_);
        glfwGetWindowSize(handle_, &windowedW_, &windowedH_);
        GLFWmonitor *monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode *mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(handle_, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    } else {
        glfwSetWindowMonitor(handle_, nullptr, windowedX_, windowedY_, windowedW_, windowedH_, 0);
    }
    fullscreen_ = enabled;
    input_.resetMouseTracking();
}

void Window::keyCallback(GLFWwindow *window, int key, int, int action, int) {
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->input_.onKey(key, action);
}

void Window::cursorCallback(GLFWwindow *window, double x, double y) {
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->input_.onMouseMove(x, y);
}

void Window::mouseButtonCallback(GLFWwindow *window, int button, int action, int) {
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    self->input_.onMouseButton(button, action);
}

void Window::framebufferCallback(GLFWwindow *window, int width, int height) {
    auto *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
    if (self->resizeCallback_) self->resizeCallback_(width, height);
}

} // namespace overloaded::platform
