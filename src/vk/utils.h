#pragma once

#include <vulkan/vulkan_core.h>

#include <format>
#include <source_location>
#include <stdexcept>
#include <string>
#include <vector>

namespace vk_utils {
inline void checkResult(
    VkResult res, std::source_location loc = std::source_location::current()) {
    if (res != VK_SUCCESS) {
        throw std::runtime_error(std::format("Vulkan error: {} at {}:{}",
                                             static_cast<int32_t>(res),
                                             loc.file_name(), loc.line()));
    }
}

std::vector<uint32_t> loadSpirvBinary(std::string path);

VkShaderModule createShaderModule(VkDevice device,
                                  const std::vector<uint32_t>& code);

}  // namespace vk_utils
