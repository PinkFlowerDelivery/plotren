#pragma once

#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

#include <utility>

#include "fmt/base.h"
#include "vk/core/device.h"
#include "vk/core/instance.h"
#include "vk/core/pdevice.h"
#include "vk/core/surface.h"

namespace vk {

class CoreContext {
    VkInstance instance_;
    VkSurfaceKHR surface_;
    VkPhysicalDevice pDevice_;
    QueueFamiliesContext familiesContext_;
    VkDevice device_;

    void cleanup() {
        vkDestroyDevice(device_, nullptr);
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
        vkDestroyInstance(instance_, nullptr);

        device_ = VK_NULL_HANDLE;
        surface_ = VK_NULL_HANDLE;
        instance_ = VK_NULL_HANDLE;
    }

   public:
    CoreContext(GLFWwindow* window) {
        instance_ = createInstance(true);
        surface_ = createSurface(instance_, window);
        auto [pDevice_, familiesContext_] =
            pickPhysicalDevice(instance_, surface_);

        device_ = createDevice(pDevice_, familiesContext_);
    }

    ~CoreContext() {
        vkDestroyDevice(device_, nullptr);
        vkDestroySurfaceKHR(instance_, surface_, nullptr);
        vkDestroyInstance(instance_, nullptr);
    }

    CoreContext(const CoreContext&) = delete;
    CoreContext& operator=(const CoreContext&) = delete;

    CoreContext(CoreContext&& other) noexcept
        : instance_(std::exchange(other.instance_, VK_NULL_HANDLE)),
          surface_(std::exchange(other.surface_, VK_NULL_HANDLE)),
          pDevice_(std::exchange(other.pDevice_, VK_NULL_HANDLE)),
          familiesContext_(std::exchange(other.familiesContext_, {})),
          device_(std::exchange(other.device_, VK_NULL_HANDLE)) {}

    CoreContext& operator=(CoreContext&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        cleanup();

        instance_ = std::exchange(other.instance_, VK_NULL_HANDLE);
        surface_ = std::exchange(other.surface_, VK_NULL_HANDLE);
        pDevice_ = std::exchange(other.pDevice_, VK_NULL_HANDLE);
        familiesContext_ = std::exchange(other.familiesContext_, {});
        device_ = std::exchange(other.device_, VK_NULL_HANDLE);

        return *this;
    }

    [[nodiscard]] VkSurfaceKHR getSurface() const { return surface_; }

    [[nodiscard]] VkPhysicalDevice getPhysicalDevice() const {
        return pDevice_;
    }
    [[nodiscard]] QueueFamiliesContext getQueueFamiliesContext() const {
        return familiesContext_;
    }
    [[nodiscard]] VkDevice getDevice() const { return device_; }
};

}  // namespace vk
