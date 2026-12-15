#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include "vk/core/core.h"
#include "vk/present/present.h"
#include "vk/renderer/renderer.h"
#include "window/window.h"

int main() {
    Window window{640, 480, "plotren"};

    vk::CoreContext ctx{window.getWindow()};
    vk::Present present{window.getWindow(), ctx};
    vk::Renderer renderer{ctx, present};

    while (!glfwWindowShouldClose(window.getWindow())) {
        renderer.drawFrame(ctx, present);
    }

    return 0;
}
