#pragma once

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

#include <vector>
#include "window.hpp"
#include "utils/vulkan_common.hpp"
#include <cstring>
#include <algorithm>
namespace Core
{
    class Device
    {
    public:
        Device(Window &window);
        ~Device();

        Device(const Device &) = delete;
        Device &operator=(const Device &) = delete;
        Device(Device &&) = delete;
        Device &operator=(Device &&) = delete;

        vk::raii::CommandPool &getCommandPool() { return commandPool; }
        vk::raii::Device &getDevice() { return device; }
        vk::raii::PhysicalDevice &getPhysicalDevice() { return physicalDevice; }
        vk::raii::SurfaceKHR &getSurface() { return surface; }
        vk::raii::Queue &getGraphicsQueue() { return queue; }
        vk::raii::Instance &getInstance() { return instance; }

        u32 findMemoryType(u32 typeFilter, vk::MemoryPropertyFlags properties);
        std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties);
        void copyBuffer(vk::raii::Buffer &srcBuffer, vk::raii::Buffer &dstBuffer, vk::DeviceSize size);

        vk::Format findSupportedFormat(const std::vector<vk::Format> &candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features) const;
        vk::Format findDepthFormat() const;
        vk::SampleCountFlagBits getMaxUsableSampleCount();

    private:
        void createInstance();
        void setupDebugMessenger();
        void createSurface();
        void pickPhysicalDevice();
        void createLogicalDevice();
        void createCommandPool();
        void printDeviceExtensions();

        bool isDeviceSuitable(vk::raii::PhysicalDevice const &physicalDevice);
        std::vector<const char *> getRequiredExtensions();

        void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &createInfo);
        // SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);
        static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
                                                              vk::DebugUtilsMessageTypeFlagsEXT type,
                                                              const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData,
                                                              void *pUserData);

        vk::raii::Context context;
        vk::raii::Instance instance = nullptr;
        vk::raii::DebugUtilsMessengerEXT debugMessenger = nullptr;
        vk::raii::SurfaceKHR surface = nullptr;
        vk::raii::PhysicalDevice physicalDevice = nullptr;

        Window &window;

        vk::raii::Device device = nullptr;
        vk::raii::Queue queue = nullptr;
        vk::raii::CommandPool commandPool = nullptr;
        vk::SampleCountFlagBits msaaSamples = vk::SampleCountFlagBits::e1;

        const std::vector<const char *> validationLayers = {"VK_LAYER_KHRONOS_validation"};
        const std::vector<const char *> requiredDeviceExtension = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

        u64 frameCount = 0;
        u32 queueIndex = ~0;
    };
}