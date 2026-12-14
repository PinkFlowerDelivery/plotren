#include "utils.h"

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <format>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <vector>

namespace vk_utils {

std::vector<uint32_t> loadSpirvBinary(std::string path) {
    std::ifstream file{path, std::ios::binary | std::ios::ate};

    if (!file.is_open()) {
        throw std::runtime_error("Failed to open the shader file.");
    }

    std::streamsize size = file.tellg();

    file.seekg(0, std::ios::beg);

    if (size % sizeof(uint32_t) != 0) {
        throw std::range_error(
            std::format("Invalid SPIR-V binary size: {}", size));
    }

    std::vector<uint32_t> code(size / sizeof(uint32_t));

    file.read(reinterpret_cast<char*>(code.data()), size);
    file.close();

    return code;
}

VkShaderModule createShaderModule(VkDevice device,
                                  const std::vector<uint32_t>& code) {
    VkShaderModuleCreateInfo createInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = code.size() * sizeof(uint32_t),
        .pCode = code.data()};

    VkShaderModule shaderModule;

    checkResult(
        vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule));

    return shaderModule;
}

}  // namespace vk_utils
