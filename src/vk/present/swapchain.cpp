#include "vk/present/swapchain.h"

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "swapchain.h"
#include "vk/core/core.h"
#include "vk/utils.h"

namespace vk {

VkSurfaceFormatKHR chooseSurfaceFormat(
    const std::vector<VkSurfaceFormatKHR>& availableFormats,
    VkFormat targetFormat,
    VkColorSpaceKHR targetColorSpace
) {
    for (const auto format : availableFormats) {
        if (format.format == targetFormat &&
            format.colorSpace == targetColorSpace) {
            return format;
        }
    }

    return availableFormats[0];
}

VkExtent2D chooseExtent(
    GLFWwindow* window, VkSurfaceCapabilitiesKHR capabilities
) {
    if (capabilities.currentExtent.width != UINT32_MAX) {
        return capabilities.currentExtent;
    }

    int32_t width, height;

    glfwGetFramebufferSize(window, &width, &height);

    VkExtent2D actualExtent = {
        static_cast<uint32_t>(width), static_cast<uint32_t>(height)
    };

    actualExtent.width = std::clamp(
        actualExtent.width,
        capabilities.minImageExtent.width,
        capabilities.maxImageExtent.width
    );

    actualExtent.height = std::clamp(
        actualExtent.height,
        capabilities.minImageExtent.height,
        capabilities.maxImageExtent.height
    );

    return actualExtent;
}

SwapchainContext createSwapchain(
    GLFWwindow* window, vk::CoreContext& coreContext
) {
    SwapchainContext context;

    uint32_t formatCount;
    vk_utils::checkResult(vkGetPhysicalDeviceSurfaceFormatsKHR(
        coreContext.getPhysicalDevice(),
        coreContext.getSurface(),
        &formatCount,
        nullptr
    ));

    std::vector<VkSurfaceFormatKHR> availableFormats(formatCount);
    vk_utils::checkResult(vkGetPhysicalDeviceSurfaceFormatsKHR(
        coreContext.getPhysicalDevice(),
        coreContext.getSurface(),
        &formatCount,
        availableFormats.data()
    ));

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    vk_utils::checkResult(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        coreContext.getPhysicalDevice(),
        coreContext.getSurface(),
        &surfaceCapabilities
    ));

    VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(
        availableFormats,
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_COLORSPACE_SRGB_NONLINEAR_KHR
    );

    context.extent = chooseExtent(window, surfaceCapabilities);
    context.format = surfaceFormat.format;

    std::vector<uint32_t> familyIndices;
    if (coreContext.getQueueFamiliesContext().isUnifiedQueue()) {
        familyIndices.push_back(
            coreContext.getQueueFamiliesContext().graphicsFamily.value()
        );
    } else {
        familyIndices.push_back(
            coreContext.getQueueFamiliesContext().graphicsFamily.value()
        );
        familyIndices.push_back(
            coreContext.getQueueFamiliesContext().presentFamily.value()
        );
    }

    VkSwapchainCreateInfoKHR createInfo{
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext = nullptr,
        .flags = 0,
        .surface = coreContext.getSurface(),
        .minImageCount = surfaceCapabilities.minImageCount + 1,
        .imageFormat = surfaceFormat.format,
        .imageColorSpace = surfaceFormat.colorSpace,
        .imageExtent = chooseExtent(window, surfaceCapabilities),
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = static_cast<uint32_t>(familyIndices.size()),
        .pQueueFamilyIndices = familyIndices.data(),
        .preTransform = surfaceCapabilities.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_FIFO_KHR,
        .clipped = VK_TRUE,
        .oldSwapchain = VK_NULL_HANDLE,
    };

    vk_utils::checkResult(vkCreateSwapchainKHR(
        coreContext.getDevice(), &createInfo, nullptr, &context.swapchain
    ));

    return context;
};
}  // namespace vk
