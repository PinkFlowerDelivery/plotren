
cmake_minimum_required(VERSION 3.28)

project(plotren VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)


if (MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()


FetchContent_Declare(
  fmt
  GIT_REPOSITORY https://github.com/fmtlib/fmt
  GIT_TAG       12.2.1 
  )

FetchContent_MakeAvailable(fmt)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

set(source 
    src/main.cpp

    src/window/window.cpp

    src/vk/core/instance.cpp
    src/vk/core/pdevice.cpp
    src/vk/core/surface.cpp
    src/vk/core/device.cpp

    src/vk/present/present.cpp
    src/vk/present/swapchain.cpp 
    src/vk/present/swapchain_images.cpp

    src/vk/renderer/pipeline.cpp 
    src/vk/renderer/renderer.cpp
    src/vk/renderer/command_buffer_manager.cpp

    src/vk/buffer.cpp

    src/vk/utils.cpp
)
add_executable(plotren ${source})

target_include_directories(plotren PRIVATE src)
target_link_libraries(plotren Vulkan::Vulkan glfw glm::glm fmt::fmt)

     # src/vk/present/present.cpp
     # src/vk/present/swapchain.cpp
     # src/vk/present/images.cpp
     # src/vk/present/imageViews.cpp
     #
     # src/vk/renderer/pipeline.cpp
     # src/vk/renderer/renderer.cpp


