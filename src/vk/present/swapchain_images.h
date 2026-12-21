#pragma once

#include <vulkan/vulkan_core.h>

#include <vector>
namespace vk {

std::vector<VkImage> getSwapchainImages(
    VkDevice device, VkSwapchainKHR swapchain
);

std::vector<VkImageView> createImageViews(
    VkDevice device, const std::vector<VkImage>& images, VkFormat imageFormat
);

}  // namespace vk
