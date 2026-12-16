#pragma once

#include <vulkan/vulkan_core.h>

#include <vector>

#include "vk/core/core.h"
#include "vk/present/present.h"

namespace vk {

void setDynamicViewportAndScissor(VkCommandBuffer cmd, VkExtent2D extent);

class Renderer {
    VkPipeline pipeline_;
    VkCommandPool commandPool_;
    VkCommandBuffer commandBuffer_;

    VkFence firstFence;
    VkSemaphore availSemaphore;
    std::vector<VkSemaphore> renderFinishedSemaphore;

    VkQueue graphicQueue;
    VkQueue presentQueue;

    void recordCommandBuffer(VkCommandBuffer cmd, VkImage image,
                             VkImageView imageView, VkExtent2D extent);

   public:
    Renderer(CoreContext& coreCtx, Present& presentCtx);
    void drawFrame(vk::CoreContext& coreCtx, vk::Present& presentCtx);
};
}  // namespace vk
