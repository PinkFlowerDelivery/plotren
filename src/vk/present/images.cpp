#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <vector>

#include "vk/utils.h"

namespace vk {

std::vector<VkImage> getSwapchainImages(VkDevice device,
                                        VkSwapchainKHR swapchain) {
    uint32_t imageCount;
    vk_utils::checkResult(
        vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr));

    std::vector<VkImage> images(imageCount);

    vk_utils::checkResult(
        vkGetSwapchainImagesKHR(device, swapchain, &imageCount, images.data()));

    return images;
}
}  // namespace vk
