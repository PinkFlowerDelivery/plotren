#pragma once

#include <vulkan/vulkan_core.h>

#include <vector>
namespace vk {
std::vector<VkImage> getSwapchainImages(VkDevice device,
                                        VkSwapchainKHR swapchain);
}
