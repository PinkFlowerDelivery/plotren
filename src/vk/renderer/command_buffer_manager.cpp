#include "command_buffer_manager.h"

#include <vulkan/vulkan_core.h>

#include "vk/core/core.h"
#include "vk/utils.h"

CommandBufferManager::~CommandBufferManager() {
    vkFreeCommandBuffers(
        device_, commandPool_, commandBuffers_.size(), commandBuffers_.data()
    );
    vkDestroyCommandPool(device_, commandPool_, nullptr);
};

void CommandBufferManager::allocateCommandPool(
    vk::CoreContext& coreCtx, uint32_t queueFamily
) {
    VkCommandPoolCreateInfo poolCreateInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = queueFamily
    };

    vk_utils::checkResult(vkCreateCommandPool(
        coreCtx.getDevice(), &poolCreateInfo, nullptr, &commandPool_
    ));
}

void CommandBufferManager::allocateCommandBuffers(
    vk::CoreContext& coreCtx, uint32_t commandBufferCount
) {
    commandBuffers_.resize(commandBufferCount);

    VkCommandBufferAllocateInfo commandBufferAllocInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = nullptr,
        .commandPool = commandPool_,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = commandBufferCount,
    };

    vk_utils::checkResult(vkAllocateCommandBuffers(
        coreCtx.getDevice(), &commandBufferAllocInfo, commandBuffers_.data()
    ));
}
