#include "window.h"

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <stdexcept>

bool Window::consumeResize() noexcept {
    const bool resized = isResized_;
    isResized_ = false;
    return resized;
}

void Window::onWindowResized(int32_t newWidth, int32_t newHeight) {
    if (newWidth < 0 || newHeight < 0) {
        return;
    }

    if (newWidth == width_ && newHeight == height_) {
        return;
    }

    width_ = newWidth;
    height_ = newHeight;

    if (width_ > 0 && height_ > 0) {
        isResized_ = true;
    }
}

Window::Window(int32_t w, int32_t h, const char* title) {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window_ = glfwCreateWindow(w, h, title, nullptr, nullptr);

    glfwGetFramebufferSize(window_, &width_, &height_);

    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);
}

VkExtent2D Window::getExtent() {
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window_, &width, &height);
    return VkExtent2D{
        width > 0 ? static_cast<uint32_t>(width) : 0u,
        height > 0 ? static_cast<uint32_t>(height) : 0u,
    };
}

Window::~Window() {
    if (window_) {
        glfwDestroyWindow(window_);
    }

    glfwTerminate();
}
