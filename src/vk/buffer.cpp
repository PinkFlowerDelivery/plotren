#include "buffer.h"

#include <vulkan/vulkan_core.h>

#include <cstring>
#include <stdexcept>

uint32_t findMemoryType(
    VkPhysicalDevice physicalDevice,
    uint32_t typeFilter,
    VkMemoryPropertyFlags properties
) {
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) &&
            (memProperties.memoryTypes[i].propertyFlags & properties) ==
                properties) {
            return i;
        }
    }

    throw std::runtime_error("Failed to find suitable memory type");
}

namespace vk {

void Buffer::cleanup() {
    device_ = VK_NULL_HANDLE;
    vkFreeMemory(device_, memory_, nullptr);
    vkDestroyBuffer(device_, buffer_, nullptr);

    memorySize_ = 0;
    elementCount_ = 0;
}

Buffer::Buffer(
    vk::CoreContext& coreCtx,
    VkDeviceSize elementSize,
    uint32_t elementCount,
    VkBufferUsageFlags usage,
    VkSharingMode sharingMode,
    VkMemoryPropertyFlags properties,
    const void* data
)
    : device_(coreCtx.getDevice()),
      memorySize_(elementSize * elementCount),
      elementCount_(elementCount) {
    VkBufferCreateInfo buffCreateInfo{};
    buffCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffCreateInfo.usage = usage;
    buffCreateInfo.sharingMode = sharingMode;
    buffCreateInfo.size = memorySize_;

    vkCreateBuffer(device_, &buffCreateInfo, nullptr, &buffer_);

    VkMemoryRequirements memReq;
    vkGetBufferMemoryRequirements(device_, buffer_, &memReq);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReq.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        coreCtx.getPhysicalDevice(), memReq.memoryTypeBits, properties
    );

    vkAllocateMemory(coreCtx.getDevice(), &allocInfo, nullptr, &memory_);

    vkBindBufferMemory(coreCtx.getDevice(), buffer_, memory_, 0);

    if (data != nullptr) {
        void* mappedData;

        vkMapMemory(
            coreCtx.getDevice(), memory_, 0, elementSize, 0, &mappedData
        );

        memcpy(mappedData, data, memorySize_);

        vkUnmapMemory(coreCtx.getDevice(), memory_);
    }
}

Buffer::~Buffer() {
    if (device_ == VK_NULL_HANDLE) {
        return;
    }
    if (buffer_ != VK_NULL_HANDLE) {
        vkDestroyBuffer(device_, buffer_, nullptr);
    }

    if (memory_ != VK_NULL_HANDLE) {
        vkFreeMemory(device_, memory_, nullptr);
    }
}

Buffer::Buffer(Buffer&& other) noexcept
    : device_(other.device_),
      buffer_(other.buffer_),
      memory_(other.memory_),
      memorySize_(other.memorySize_),
      elementCount_(other.elementCount_) {
    other.device_ = VK_NULL_HANDLE;
    other.buffer_ = VK_NULL_HANDLE;
    other.memory_ = VK_NULL_HANDLE;
    other.memorySize_ = 0;
    other.elementCount_ = 0;
};

Buffer& Buffer::operator=(Buffer&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    cleanup();

    device_ = other.device_;
    buffer_ = other.buffer_;
    memory_ = other.memory_;
    memorySize_ = other.memorySize_;
    elementCount_ = other.elementCount_;

    other.device_ = VK_NULL_HANDLE;
    other.buffer_ = VK_NULL_HANDLE;
    other.memory_ = VK_NULL_HANDLE;
    other.memorySize_ = 0;
    other.elementCount_ = 0;

    return *this;
};
}  // namespace vk
