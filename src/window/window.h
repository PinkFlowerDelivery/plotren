#pragma once

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <cstdint>

class Window {
    GLFWwindow* window_;
    int32_t width_ = 0;
    int32_t height_ = 0;
    bool isResized_ = false;

    static void framebufferSizeCallback(
        GLFWwindow* window, int width, int height
    ) {
        auto* app = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (app) {
            app->onWindowResized(width, height);
        }
    }

    void onWindowResized(int32_t width, int32_t height);

   public:
    Window(int32_t w, int32_t h, const char* title);

    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] GLFWwindow* getWindow() const { return window_; }
    [[nodiscard]] VkExtent2D getExtent();

    bool consumeResize() noexcept;
};
