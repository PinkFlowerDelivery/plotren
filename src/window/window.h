#pragma once

#include <GLFW/glfw3.h>

#include <cstdint>

class Window {
    GLFWwindow* window_;

   public:
    Window(int32_t w, int32_t h, const char* title);

    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] GLFWwindow* getWindow() const { return window_; }
};
