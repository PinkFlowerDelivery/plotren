#pragma once

#include <vulkan/vulkan_core.h>

#include "vk/core/core.h"
#include "vk/present/present.h"

namespace vk {
class Renderer {
    VkPipeline pipeline_;
    VkCommandPool commandPool_;
    VkCommandBuffer commandBuffer_;

   public:
    Renderer(CoreContext& coreCtx, Present& presentCtx);
    void drawFrame(vk::CoreContext& coreCtx, vk::Present& presentCtx);
};
}  // namespace vk
