#pragma once

#include <vulkan/vulkan_core.h>

#include "vk/core/pdevice.h"

VkDevice createDevice(VkPhysicalDevice physDevice,
                      QueueFamiliesContext familiesContext);
