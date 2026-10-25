module;

#include <vulkan/vulkan_core.h>

#include <cstdint>
#include <format>
#include <fstream>
#include <ios>
#include <source_location>
#include <stdexcept>
#include <vector>

export module vkUtils;

namespace vkUtils {

export inline void checkResult(
    VkResult res, std::source_location loc = std::source_location::current()) {
    if (res != VK_SUCCESS) {
        throw std::runtime_error(std::format("Vulkan error: {} at {}:{}",
                                             static_cast<int32_t>(res),
                                             loc.file_name(), loc.line()));
    }
}

export std::vector<uint32_t> loadSpirvBinary(std::string path) {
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

export VkShaderModule createShaderModule(VkDevice device,
                                         const std::vector<uint32_t>& code) {
    VkShaderModuleCreateInfo createInfo{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = code.size(),
        .pCode = code.data()};

    VkShaderModule shaderModule;

    vkUtils::checkResult(
        vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule));

    return shaderModule;
}

}  // namespace vkUtils
