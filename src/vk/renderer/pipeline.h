#pragma once

#include <vulkan/vulkan_core.h>

#include <vector>

namespace vk {

class PipelineBuilder {
    VkDevice device_;
    VkFormat colorFormat_ = VK_FORMAT_UNDEFINED;

   public:
    std::vector<VkShaderModule> shaderModules;
    std::vector<VkPipelineShaderStageCreateInfo> shaderStages;

    std::vector<VkVertexInputBindingDescription> vertexBindingDescriptions{};
    std::vector<VkVertexInputAttributeDescription>
        vertexAttributeDescriptions{};
    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};

    VkPipelineInputAssemblyStateCreateInfo assemblyInfo{};
    VkPipelineDynamicStateCreateInfo dynamicStateInfo{};
    VkPipelineViewportStateCreateInfo viewportInfo{};
    VkPipelineRasterizationStateCreateInfo rasterizationInfo{};
    VkPipelineMultisampleStateCreateInfo multisampleInfo{};
    VkPipelineDepthStencilStateCreateInfo depthStencilInfo{};

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    VkPipelineColorBlendStateCreateInfo colorBlendInfo{};

    VkPipelineRenderingCreateInfo renderingInfo{};
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

    std::vector<VkDynamicState> dynamicStates = {
        VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR
    };

    PipelineBuilder(VkDevice device) : device_(device) {}
    ~PipelineBuilder() {
        for (auto& module : shaderModules) {
            vkDestroyShaderModule(device_, module, nullptr);
        }
    };

    PipelineBuilder& addShader(
        VkShaderStageFlagBits stage, const std::vector<uint32_t>& code
    );
    PipelineBuilder& addVertexBinding(
        uint32_t binding,
        uint32_t stride,
        VkVertexInputRate inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    );

    PipelineBuilder& addVertexAttribute(
        uint32_t location, uint32_t binding, VkFormat format, uint32_t offset
    );

    PipelineBuilder& setColorFormat(VkFormat format);
    PipelineBuilder& setPipelineLayout(VkPipelineLayout layout);

    PipelineBuilder& useDefaultConfiguration();

    VkPipeline build();
};
}  // namespace vk
