#include "vk/renderer/renderer.h"

#include <vulkan/vulkan_core.h>

#include <cstdint>

#include "fmt/base.h"
#include "vk/buffer.h"
#include "vk/renderer/barrier_helper.h"
#include "vk/renderer/command_buffer_manager.h"
#include "vk/renderer/pipeline.h"
#include "vk/utils.h"
#include "vk/vertex.h"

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

Renderer::~Renderer() {
    vkDeviceWaitIdle(device_);

    vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr);
    vkDestroyPipeline(device_, pipeline_, nullptr);

    vkDestroyCommandPool(device_, commandPool_, nullptr);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroyFence(device_, inFlightFence_[i], nullptr);
        vkDestroySemaphore(device_, imageAvailableSemaphore_[i], nullptr);
    }

    for (const auto& semaphore : renderFinishedSemaphore_) {
        vkDestroySemaphore(device_, semaphore, nullptr);
    };
}

void Renderer::createSyncObjects(VkDevice device, uint32_t imagesSize) {
    inFlightFence_.resize(MAX_FRAMES_IN_FLIGHT);
    imageAvailableSemaphore_.resize(MAX_FRAMES_IN_FLIGHT);
    renderFinishedSemaphore_.resize(imagesSize);

    VkFenceCreateInfo fenceCreateInfo{};
    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    VkSemaphoreCreateInfo semaphoreCreateInfo{};
    semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vk_utils::checkResult(
            vkCreateFence(device, &fenceCreateInfo, nullptr, &inFlightFence_[i])
        );

        vk_utils::checkResult(vkCreateSemaphore(
            device, &semaphoreCreateInfo, nullptr, &imageAvailableSemaphore_[i]
        ));
    }

    for (uint32_t i = 0; i < imagesSize; i++) {
        vk_utils::checkResult(vkCreateSemaphore(
            device, &semaphoreCreateInfo, nullptr, &renderFinishedSemaphore_[i]
        ));
    }
}

Renderer::Renderer(vk::CoreContext& coreCtx, vk::Present& presentCtx)
    : device_(coreCtx.getDevice()), cmdBufferManager_(coreCtx.getDevice()) {
    VkPipelineLayoutCreateInfo layoutCreateInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .setLayoutCount = 0,
        .pSetLayouts = nullptr,
        .pushConstantRangeCount = 0,
        .pPushConstantRanges = nullptr,
    };

    vk_utils::checkResult(vkCreatePipelineLayout(
        coreCtx.getDevice(), &layoutCreateInfo, nullptr, &pipelineLayout_
    ));

    PipelineBuilder pipelineBuilder(coreCtx.getDevice());

    pipeline_ = pipelineBuilder
                    .addShader(
                        VK_SHADER_STAGE_VERTEX_BIT,
                        vk_utils::loadSpirvBinary("shaders/vert.spv")
                    )
                    .addShader(
                        VK_SHADER_STAGE_FRAGMENT_BIT,
                        vk_utils::loadSpirvBinary("shaders/frag.spv")
                    )
                    .addVertexBinding(0, sizeof(Vertex))
                    .addVertexAttribute(
                        0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, pos)
                    )
                    .setColorFormat(presentCtx.getImageFormat())
                    .setPipelineLayout(pipelineLayout_)
                    .useDefaultConfiguration()
                    .build();

    cmdBufferManager_.allocateCommandPool(
        coreCtx, coreCtx.getQueueFamiliesContext().graphicsFamily.value()
    );
    cmdBufferManager_.allocateCommandBuffers(coreCtx, MAX_FRAMES_IN_FLIGHT);

    vkGetDeviceQueue(
        coreCtx.getDevice(),
        coreCtx.getQueueFamiliesContext().graphicsFamily.value(),
        0,
        &graphicQueue_
    );

    vkGetDeviceQueue(
        coreCtx.getDevice(),
        coreCtx.getQueueFamiliesContext().presentFamily.value(),
        0,
        &presentQueue_
    );

    createSyncObjects(coreCtx.getDevice(), presentCtx.getImages().size());
}

void Renderer::recordCommandBuffer(
    VkCommandBuffer cmd,
    VkImage image,
    VkImageView imageView,
    VkExtent2D extent,
    const Buffer& buffer
) {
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

    VkDeviceSize offset = {0};
    VkBuffer vertexBuffer = buffer.getBuffer();
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer, &offset);

    barrier_helper::transitionImageLayout(
        cmd,
        image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,
        VK_ACCESS_2_NONE,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
    );

    vkCmdBeginRendering(cmd, &renderingInfo);

    setDynamicViewportAndScissor(cmd, extent);
    vkCmdDraw(cmd, buffer.getElementCount(), 1, 0, 0);

    vkCmdEndRendering(cmd);

    barrier_helper::transitionImageLayout(
        cmd,
        image,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
        VK_ACCESS_2_NONE
    );

    vkEndCommandBuffer(cmd);
}

void Renderer::drawFrame(
    vk::CoreContext& coreCtx,
    vk::Present& presentCtx,
    const Buffer& buffer,
    VkExtent2D imageExtent
) {
    vk_utils::checkResult(vkWaitForFences(
        coreCtx.getDevice(),
        1,
        &inFlightFence_[currentFrame_],
        VK_TRUE,
        UINT32_MAX
    ));
    vkResetFences(coreCtx.getDevice(), 1, &inFlightFence_[currentFrame_]);

    uint32_t imageIndex = 0;

    VkCommandBuffer currentCommandBuffer =
        cmdBufferManager_.getBuffer(currentFrame_);

    VkResult acquireNextImageResult = vkAcquireNextImageKHR(
        coreCtx.getDevice(),
        presentCtx.getSwapchain(),
        UINT32_MAX,
        imageAvailableSemaphore_[currentFrame_],
        VK_NULL_HANDLE,
        &imageIndex
    );

    recordCommandBuffer(
        currentCommandBuffer,
        presentCtx.getImages()[imageIndex],
        presentCtx.getImageViews()[imageIndex],
        presentCtx.getImageExtent(),
        std::move(buffer)
    );

    VkPipelineStageFlags waitStage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    VkSubmitInfo sumbitInfo{};
    sumbitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    sumbitInfo.commandBufferCount = 1;
    sumbitInfo.waitSemaphoreCount = 1;
    sumbitInfo.pWaitSemaphores = &imageAvailableSemaphore_[currentFrame_];
    sumbitInfo.signalSemaphoreCount = 1;
    sumbitInfo.pSignalSemaphores = &renderFinishedSemaphore_[imageIndex];
    sumbitInfo.pCommandBuffers = &currentCommandBuffer;
    sumbitInfo.pWaitDstStageMask = &waitStage;

    vk_utils::checkResult(vkQueueSubmit(
        graphicQueue_, 1, &sumbitInfo, inFlightFence_[currentFrame_]
    ));

    VkSwapchainKHR swapchain = presentCtx.getSwapchain();
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinishedSemaphore_[imageIndex];
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pImageIndices = &imageIndex;

    vk_utils::checkResult(vkQueuePresentKHR(presentQueue_, &presentInfo));

    if (acquireNextImageResult == VK_ERROR_OUT_OF_DATE_KHR ||
        acquireNextImageResult == VK_SUBOPTIMAL_KHR) {
        presentCtx.recreateSwapchain(imageExtent, coreCtx);
        return;
    }

    currentFrame_ = (currentFrame_ + 1) % MAX_FRAMES_IN_FLIGHT;
};
};  // namespace vk
