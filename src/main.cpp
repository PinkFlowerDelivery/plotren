#define GLFW_INCLUDE_VULKAN

#include <GLFW/glfw3.h>
#include <fmt/base.h>
#include <vulkan/vulkan_core.h>

#include <vector>

#include "vk/buffer.h"
#include "vk/core/core.h"
#include "vk/present/present.h"
#include "vk/renderer/renderer.h"
#include "vk/vertex.h"
#include "window/window.h"

const float xMin = -10.0f;
const float xMax = 10.0f;
const float yMin = -10.0f;
const float yMax = 10.0f;

double evalFn(double value) { return 1 / value; }

std::vector<Vertex> coordsToNDC(VkExtent2D extent) {
    std::vector<Vertex> vertices;

    vertices.reserve(extent.width + 1);

    for (size_t px = 0; px < extent.width; px++) {
        float t = static_cast<float>(px) / static_cast<float>(extent.width);

        double xWorld = xMin + t * (xMax - xMin);
        double yWorld = evalFn(xWorld);

        double ndcX = 2.0f * ((xWorld - xMin) / (xMax - xMin)) - 1.0f;
        double ndcY = 1.0f - 2.0f * ((yWorld - yMin) / (yMax - yMin));

        vertices.push_back({{ndcX, ndcY}});
    }

    return vertices;
}

int main() {
    Window window{640, 480, "plotren"};

    vk::CoreContext ctx{window.getWindow()};
    vk::Present present{window.getExtent(), ctx};

    auto verticies = coordsToNDC(present.getImageExtent());

    vk::Buffer vertexBuffer{
        ctx,
        sizeof(Vertex),
        static_cast<uint32_t>(verticies.size()),
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_SHARING_MODE_EXCLUSIVE,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        verticies.data()
    };

    vk::Renderer renderer{ctx, present};

    while (!glfwWindowShouldClose(window.getWindow())) {
        if (window.consumeResize()) {
            present.recreateSwapchain(window.getExtent(), ctx);
        }
        renderer.drawFrame(ctx, present, vertexBuffer, window.getExtent());
        glfwPollEvents();
    }

    return 0;
}
