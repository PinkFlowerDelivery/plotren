#pragma once

#include <vulkan/vulkan_core.h>

#include <vector>

#include "vk/buffer.h"
#include "vk/core/core.h"
#include "vk/present/present.h"
#include "vk/renderer/command_buffer_manager.h"

namespace vk {

void setDynamicViewportAndScissor(VkCommandBuffer cmd, VkExtent2D extent);

class Renderer {
    VkDevice device_;

    VkPipeline pipeline_;
    VkPipelineLayout pipelineLayout_;

    VkCommandPool commandPool_;
    std::vector<VkCommandBuffer> commandBuffer_;

    const size_t MAX_FRAMES_IN_FLIGHT = 2;
    size_t currentFrame_ = 0;

    std::vector<VkFence> inFlightFence_;
    std::vector<VkSemaphore> imageAvailableSemaphore_;
    std::vector<VkSemaphore> renderFinishedSemaphore_;

    CommandBufferManager cmdBufferManager_;

    VkQueue graphicQueue_;
    VkQueue presentQueue_;

    void recordCommandBuffer(
        VkCommandBuffer cmd,
        VkImage image,
        VkImageView imageView,
        VkExtent2D extent,
        const Buffer& buffer
    );

   public:
    Renderer(CoreContext& coreCtx, Present& presentCtx);
    ~Renderer();

    void drawFrame(
        vk::CoreContext& coreCtx,
        vk::Present& presentCtx,
        const Buffer& buffer,
        VkExtent2D imageExtent
    );

    void createSyncObjects(VkDevice device, uint32_t imagesSize);
};
}  // namespace vk
