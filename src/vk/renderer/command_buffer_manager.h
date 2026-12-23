#pragma once

#include <vulkan/vulkan_core.h>

#include <vector>

#include "vk/core/core.h"

// Allocate commandPool
// Allocate CommandBuffers by request
class CommandBufferManager {
    VkDevice device_;
    VkCommandPool commandPool_;
    std::vector<VkCommandBuffer> commandBuffers_;

   public:
    CommandBufferManager(VkDevice device) : device_(device) {};
    ~CommandBufferManager();

    void allocateCommandPool(vk::CoreContext& coreCtx, uint32_t queueFamily);
    void allocateCommandBuffers(
        vk::CoreContext& coreCtx, uint32_t commandBufferCount
    );

    [[nodiscard]] VkCommandBuffer getBuffer(size_t index) const {
        return commandBuffers_[index];
    }
    [[nodiscard]] size_t getCommandBufferSize() const {
        return commandBuffers_.size();
    }
};
