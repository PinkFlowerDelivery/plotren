#pragma once

#include <vulkan/vulkan_core.h>

#include <cstdint>

#include "vk/core/core.h"

namespace vk {

class Buffer {
    VkDevice device_ = VK_NULL_HANDLE;
    VkBuffer buffer_ = VK_NULL_HANDLE;
    VkDeviceMemory memory_ = VK_NULL_HANDLE;
    VkDeviceSize memorySize_;
    uint32_t elementCount_;

    void cleanup();

   public:
    Buffer(
        vk::CoreContext& coreCtx,
        VkDeviceSize elementSize,
        uint32_t elementCount,
        VkBufferUsageFlags usage,
        VkSharingMode sharingMode,
        VkMemoryPropertyFlags properties,
        const void* data = nullptr
    );

    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    Buffer(Buffer&& other) noexcept;

    Buffer& operator=(Buffer&& other) noexcept;

    [[nodiscard]] VkBuffer getBuffer() const { return buffer_; }
    [[nodiscard]] uint32_t getElementCount() const { return elementCount_; }
};
}  // namespace vk
