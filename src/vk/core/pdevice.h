#pragma once

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <optional>
#include <utility>

struct QueueFamiliesContext {
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    [[nodiscard]] bool isUnifiedQueue() const {
        return graphicsFamily.has_value() && presentFamily.has_value() &&
               graphicsFamily.value() == presentFamily.value();
    }

    [[nodiscard]] bool isComplete() const {
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

std::pair<VkPhysicalDevice, QueueFamiliesContext> pickPhysicalDevice(
    VkInstance instance, VkSurfaceKHR surface
);
