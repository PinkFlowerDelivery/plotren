#include "vk/renderer/renderer.h"

#include <vulkan/vulkan_core.h>

#include "vk/renderer/pipeline.h"
#include "vk/utils.h"

struct Vertex {
    float pos;
};

namespace vk {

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
}

void Renderer::drawFrame(vk::CoreContext& coreCtx, vk::Present& presentCtx) {
    uint32_t imageIndex = 1;

    VkRenderingAttachmentInfo colorAttachment{};
    colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorAttachment.pNext = nullptr;
    colorAttachment.imageView = presentCtx.getImageViews()[imageIndex];
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

    VkRenderingInfo renderingInfo{
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .pNext = nullptr,
        .flags = 0,
        .renderArea = {.offset = {0, 0}, .extent = presentCtx.getImageExtent()},
        .layerCount = 1,
        .viewMask = 0,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachment,
        .pDepthAttachment = nullptr,
        .pStencilAttachment = nullptr,
    };

    VkImageMemoryBarrier2 colorBarrier{};
    colorBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    colorBarrier.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    colorBarrier.srcAccessMask = VK_ACCESS_2_NONE;
    colorBarrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    colorBarrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    colorBarrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorBarrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorBarrier.image = presentCtx.getImages()[imageIndex];
    colorBarrier.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                     .baseMipLevel = 0,
                                     .levelCount = 1,
                                     .baseArrayLayer = 0,
                                     .layerCount = 1};

    VkImageMemoryBarrier2 presentBarrier{};
    presentBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    presentBarrier.srcStageMask =
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    presentBarrier.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    presentBarrier.dstStageMask =
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    presentBarrier.dstAccessMask = VK_ACCESS_2_NONE;
    presentBarrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    presentBarrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    presentBarrier.image = presentCtx.getImages()[imageIndex];
    presentBarrier.subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                       .baseMipLevel = 0,
                                       .levelCount = 1,
                                       .baseArrayLayer = 0,
                                       .layerCount = 1};

    VkDependencyInfo colorDepInfo{};
    colorDepInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    colorDepInfo.pImageMemoryBarriers = &colorBarrier;
    colorDepInfo.imageMemoryBarrierCount = 1;

    VkDependencyInfo presentDepInfo{};
    presentDepInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    presentDepInfo.pImageMemoryBarriers = &presentBarrier;
    presentDepInfo.imageMemoryBarrierCount = 1;

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    vkResetCommandBuffer(commandBuffer_, 0);

    vkBeginCommandBuffer(commandBuffer_, &beginInfo);
    vkCmdBindPipeline(commandBuffer_, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      pipeline_);
    vkCmdPipelineBarrier2(commandBuffer_, &colorDepInfo);

    vkCmdBeginRendering(commandBuffer_, &renderingInfo);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = static_cast<float>(presentCtx.getImageExtent().height);
    ;
    viewport.width = static_cast<float>(presentCtx.getImageExtent().width);
    viewport.height = -static_cast<float>(presentCtx.getImageExtent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    vkCmdSetViewport(commandBuffer_, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {.x = 0, .y = 0};
    scissor.extent = presentCtx.getImageExtent();
    vkCmdSetScissor(commandBuffer_, 0, 1, &scissor);

    vkCmdDraw(commandBuffer_, 3, 1, 0, 0);

    vkCmdEndRendering(commandBuffer_);

    vkCmdPipelineBarrier2(commandBuffer_, &presentDepInfo);
    vkEndCommandBuffer(commandBuffer_);
};
};  // namespace vk
