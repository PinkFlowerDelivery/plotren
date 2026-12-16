#include "vk/renderer/renderer.h"

#include <vulkan/vulkan_core.h>

#include <cstdint>

#include "vk/renderer/barrierHelper.h"
#include "vk/renderer/pipeline.h"
#include "vk/utils.h"

struct Vertex {
    float pos;
};

namespace vk {

void setDynamicViewportAndScissor(VkCommandBuffer cmd, VkExtent2D extent) {
    const auto w = static_cast<float>(extent.width);
    const auto h = static_cast<float>(extent.height);

    VkViewport viewport{
        .x = 0.0f,
        .y = h,
        .width = w,
        .height = -h,
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };
    VkRect2D scissor{
        .offset = {.x = 0, .y = 0},
        .extent = extent,
    };

    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
}

Renderer::Renderer(vk::CoreContext& coreCtx, vk::Present& presentCtx) {
    VkPipelineLayoutCreateInfo layoutCreateInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .setLayoutCount = 0,
        .pSetLayouts = nullptr,
        .pushConstantRangeCount = 0,
        .pPushConstantRanges = nullptr,
    };

    VkPipelineLayout layout;
    vk_utils::checkResult(vkCreatePipelineLayout(
        coreCtx.getDevice(), &layoutCreateInfo, nullptr, &layout));

    PipelineBuilder pipelineBuilder(coreCtx.getDevice());

    pipeline_ = pipelineBuilder
                    .addShader(VK_SHADER_STAGE_VERTEX_BIT,
                               vk_utils::loadSpirvBinary("shaders/vert.spv"))
                    .addShader(VK_SHADER_STAGE_FRAGMENT_BIT,
                               vk_utils::loadSpirvBinary("shaders/frag.spv"))
                    .addVertexBinding(0, sizeof(Vertex))
                    .addVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT,
                                        offsetof(Vertex, pos))
                    .setColorFormat(presentCtx.getImageFormat())
                    .setPipelineLayout(layout)
                    .useDefaultConfiguration()
                    .build();

    VkCommandPoolCreateInfo poolCreateInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex =
            coreCtx.getQueueFamiliesContext().presentFamily.value()};

    vk_utils::checkResult(vkCreateCommandPool(
        coreCtx.getDevice(), &poolCreateInfo, nullptr, &commandPool_));

    VkCommandBufferAllocateInfo commandBufferAllocInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = nullptr,
        .commandPool = commandPool_,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };

    vk_utils::checkResult(vkAllocateCommandBuffers(
        coreCtx.getDevice(), &commandBufferAllocInfo, &commandBuffer_));

    VkFenceCreateInfo fenceCI{};
    fenceCI.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCI.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    fenceCI.pNext = nullptr;

    vkCreateFence(coreCtx.getDevice(), &fenceCI, nullptr, &firstFence);

    VkSemaphoreCreateInfo semaCI{};
    semaCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    vkCreateSemaphore(coreCtx.getDevice(), &semaCI, nullptr, &availSemaphore);

    for (size_t i = 0; i < presentCtx.getImages().size(); i++) {
        VkSemaphore sema;

        VkSemaphoreCreateInfo finSemaCI{};
        finSemaCI.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        vkCreateSemaphore(coreCtx.getDevice(), &finSemaCI, nullptr, &sema);
        renderFinishedSemaphore.push_back(sema);
    }

    vkGetDeviceQueue(coreCtx.getDevice(),
                     coreCtx.getQueueFamiliesContext().graphicsFamily.value(),
                     0, &graphicQueue);

    vkGetDeviceQueue(coreCtx.getDevice(),
                     coreCtx.getQueueFamiliesContext().presentFamily.value(), 0,
                     &presentQueue);
}

void Renderer::recordCommandBuffer(VkCommandBuffer cmd, VkImage image,
                                   VkImageView imageView, VkExtent2D extent) {
    VkRenderingAttachmentInfo colorAttachment{};
    colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorAttachment.pNext = nullptr;
    colorAttachment.imageView = imageView;
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

    VkRenderingInfo renderingInfo{
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .pNext = nullptr,
        .flags = 0,
        .renderArea = {.offset = {0, 0}, .extent = extent},
        .layerCount = 1,
        .viewMask = 0,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachment,
        .pDepthAttachment = nullptr,
        .pStencilAttachment = nullptr,
    };

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    vkResetCommandBuffer(cmd, 0);
    vkBeginCommandBuffer(cmd, &beginInfo);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);

    barrier_helper::transitionImageLayout(
        cmd, {
                 .image = image,
                 .srcStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
                 .srcAccess = VK_ACCESS_2_NONE,
                 .dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                 .dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                 .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                 .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
             });

    vkCmdBeginRendering(cmd, &renderingInfo);

    setDynamicViewportAndScissor(cmd, extent);
    vkCmdDraw(cmd, 3, 1, 0, 0);

    vkCmdEndRendering(cmd);

    barrier_helper::transitionImageLayout(
        cmd, {
                 .image = image,
                 .srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                 .srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                 .dstStage = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
                 .dstAccess = VK_ACCESS_2_NONE,
                 .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                 .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
             });

    vkEndCommandBuffer(cmd);
}

void Renderer::drawFrame(vk::CoreContext& coreCtx, vk::Present& presentCtx) {
    vkWaitForFences(coreCtx.getDevice(), 1, &firstFence, VK_TRUE, UINT64_MAX);
    vkResetFences(coreCtx.getDevice(), 1, &firstFence);

    uint32_t imageIndex = 0;

    vkAcquireNextImageKHR(coreCtx.getDevice(), presentCtx.getSwapchain(),
                          UINT32_MAX, availSemaphore, VK_NULL_HANDLE,
                          &imageIndex);

    recordCommandBuffer(commandBuffer_, presentCtx.getImages()[imageIndex],
                        presentCtx.getImageViews()[imageIndex],
                        presentCtx.getImageExtent());

    VkPipelineStageFlags waitStage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSubmitInfo sumbitInfo{};
    sumbitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    sumbitInfo.commandBufferCount = 1;
    sumbitInfo.waitSemaphoreCount = 1;
    sumbitInfo.pWaitSemaphores = &availSemaphore;
    sumbitInfo.signalSemaphoreCount = 1;
    sumbitInfo.pSignalSemaphores = &renderFinishedSemaphore[imageIndex];
    sumbitInfo.pCommandBuffers = &commandBuffer_;
    sumbitInfo.pWaitDstStageMask = &waitStage;

    vk_utils::checkResult(
        vkQueueSubmit(graphicQueue, 1, &sumbitInfo, firstFence));

    VkSwapchainKHR swapchain = presentCtx.getSwapchain();
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinishedSemaphore[imageIndex];
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pImageIndices = &imageIndex;

    vk_utils::checkResult(vkQueuePresentKHR(presentQueue, &presentInfo));
};
};  // namespace vk
