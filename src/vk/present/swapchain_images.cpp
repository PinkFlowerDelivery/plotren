#include "swapchain_images.h"

#include "vk/utils.h"

namespace vk {

std::vector<VkImage> getSwapchainImages(
    VkDevice device, VkSwapchainKHR swapchain
) {
    uint32_t imageCount;
    vk_utils::checkResult(
        vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr)
    );

    std::vector<VkImage> images(imageCount);

    vk_utils::checkResult(
        vkGetSwapchainImagesKHR(device, swapchain, &imageCount, images.data())
    );

    return images;
}

std::vector<VkImageView> createImageViews(
    VkDevice device, const std::vector<VkImage>& images, VkFormat imageFormat
) {
    std::vector<VkImageView> imageViews(images.size());

    for (size_t i = 0; i < images.size(); i++) {
        VkImageViewCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .image = images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = imageFormat,
            .components =
                {VK_COMPONENT_SWIZZLE_IDENTITY,
                 VK_COMPONENT_SWIZZLE_IDENTITY,
                 VK_COMPONENT_SWIZZLE_IDENTITY,
                 VK_COMPONENT_SWIZZLE_IDENTITY},
            .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}
        };

        vk_utils::checkResult(
            vkCreateImageView(device, &createInfo, nullptr, &imageViews[i])
        );
    }

    return imageViews;
};
}  // namespace vk
