#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>

#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif
#define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include "glfw_guard.hpp"

#include <iostream>
#include <cstdlib>

class Renderer{
    private:
    GlfwGuard glfwGuard;
    GLFWwindow *window = nullptr;
    vk::raii::SurfaceKHR windowSurface = nullptr;

    vk::raii::Context vulkanContext;
    vk::raii::Instance vulkanInstance = nullptr;

    vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;

    vk::raii::PhysicalDevice physicalDevice = nullptr;
    vk::raii::Device logicalDevice = nullptr;
    vk::raii::Queue graphicsQueue = nullptr;

    void setupDebugMessager();
    bool setupDevices();

    public:
    bool init();
    void run();
    void cleanup();
};