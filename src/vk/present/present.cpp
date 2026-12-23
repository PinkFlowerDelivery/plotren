#include "present.h"

#include <vulkan/vulkan_core.h>

#include <utility>

#include "swapchain_images.h"
#include "vk/present/swapchain.h"

namespace vk {
void Present::cleanup() {
    if (device_ == VK_NULL_HANDLE) {
        return;
    }

    for (const auto& imageView : imageViews_) {
        vkDestroyImageView(device_, imageView, nullptr);
    }

    vkDestroySwapchainKHR(device_, swapchainContext_.swapchain, nullptr);
};

Present::Present(Present&& other) noexcept
    : device_(other.device_),
      swapchainContext_(std::exchange(other.swapchainContext_, {})),
      images_(std::move(other.images_)),
      imageViews_(std::move(other.imageViews_)) {};

Present& Present::operator=(Present&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    cleanup();

    device_ = std::exchange(other.device_, VK_NULL_HANDLE);
    swapchainContext_ = std::exchange(other.swapchainContext_, {});
    images_ = std::move(other.images_);
    imageViews_ = std::move(other.imageViews_);

    return *this;
}

Present::Present(VkExtent2D imageExtent, vk::CoreContext& coreCtx) {
    device_ = coreCtx.getDevice();
    swapchainContext_ = createSwapchain(imageExtent, coreCtx);
    images_ =
        getSwapchainImages(coreCtx.getDevice(), swapchainContext_.swapchain);
    imageViews_ = createImageViews(
        coreCtx.getDevice(), images_, swapchainContext_.format
    );
}

Present::~Present() { cleanup(); }

void Present::recreateSwapchain(VkExtent2D extent, CoreContext& ctx) {
    vkDeviceWaitIdle(ctx.getDevice());

    cleanup();

    swapchainContext_ = createSwapchain(extent, ctx);
    images_ = getSwapchainImages(ctx.getDevice(), swapchainContext_.swapchain);
    imageViews_ = createImageViews(device_, images_, swapchainContext_.format);
}
};  // namespace vk
