#pragma once

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <vector>

#include "vk/core/core.h"
#include "vk/present/swapchain.h"

namespace vk {

class Present {
    // Store the device here for cleanup in the dtor
    VkDevice device_;

    SwapchainContext swapchainContext_;
    std::vector<VkImage> images_;
    std::vector<VkImageView> imageViews_;

    void cleanup();

   public:
    Present(VkExtent2D imageExtent, vk::CoreContext& coreCtx);
    ~Present();

    Present(const Present&) = delete;
    Present& operator=(const CoreContext&) = delete;

    Present(Present&& other) noexcept;
    Present& operator=(Present&& other) noexcept;

    void recreateSwapchain(VkExtent2D imageExtent, CoreContext& ctx);

    [[nodiscard]] VkSwapchainKHR getSwapchain() {
        return swapchainContext_.swapchain;
    }

    [[nodiscard]] VkFormat getImageFormat() const {
        return swapchainContext_.format;
    }
    [[nodiscard]] VkExtent2D getImageExtent() const {
        return swapchainContext_.extent;
    }
    [[nodiscard]] std::vector<VkImageView>& getImageViews() {
        return imageViews_;
    }
    [[nodiscard]] std::vector<VkImage>& getImages() { return images_; }
};
}  // namespace vk
