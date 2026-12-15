#pragma once

#include <vulkan/vulkan_core.h>

#include "vk/core/core.h"

namespace vk {
struct SwapchainContext {
    VkSwapchainKHR swapchain;
    VkFormat format;
    VkExtent2D extent;
};

SwapchainContext createSwapchain(GLFWwindow* window,
                                 vk::CoreContext& coreContext);

}  // namespace vk
