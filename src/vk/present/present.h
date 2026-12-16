#pragma once

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <vector>

#include "vk/core/core.h"
#include "vk/present/imageViews.h"
#include "vk/present/images.h"
#include "vk/present/swapchain.h"

namespace vk {

class Present {
    // Store the device here for cleanup in the dtor
    VkDevice device_;

    SwapchainContext swapchainContext_;
    std::vector<VkImage> images_;
    std::vector<VkImageView> imageViews_;

   public:
    Present(const Present&) = delete;
    Present& operator=(const CoreContext&) = delete;

    Present(Present&& other) noexcept {
        device_ = other.device_;
        swapchainContext_ = other.swapchainContext_;
        images_ = other.images_;
        imageViews_ = other.imageViews_;
    }

    Present(GLFWwindow* window, vk::CoreContext& coreCtx) {
        swapchainContext_ = createSwapchain(window, coreCtx);
        images_ = getSwapchainImages(coreCtx.getDevice(),
                                     swapchainContext_.swapchain);
        imageViews_ = createImageViews(coreCtx.getDevice(), images_,
                                       swapchainContext_.format);
    }
    ~Present() {
        for (const auto& imageView : imageViews_) {
            vkDestroyImageView(device_, imageView, nullptr);
        }

        for (const auto& image : images_) {
            vkDestroyImage(device_, image, nullptr);
        }

        vkDestroySwapchainKHR(device_, swapchainContext_.swapchain, nullptr);
    }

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
