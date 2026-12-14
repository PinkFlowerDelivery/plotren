#include "window.h"

#include <stdexcept>

Window::Window(int32_t w, int32_t h, const char* title) {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window_ = glfwCreateWindow(w, h, title, nullptr, nullptr);
}

Window::~Window() {
    if (window_) {
        glfwDestroyWindow(window_);
    }

    glfwTerminate();
}
