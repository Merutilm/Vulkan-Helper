//
// Created by Merutilm on 2025-07-09.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#include <vulkan-helper/core/PhysicalDeviceLoader.hpp>

#include <vulkan-helper/base/vkh_base.hpp>
#include <vulkan-helper/util/PhysicalDeviceUtils.hpp>

#include "vulkan-helper/engine/window/PlatformWindow.hpp"

namespace merutilm::vkh {

    PhysicalDeviceLoader::PhysicalDeviceLoader(Instance &instance) : instance(instance) {
        PhysicalDeviceLoader::init();
    }

    PhysicalDeviceLoader::~PhysicalDeviceLoader() { PhysicalDeviceLoader::cleanup(); }

    VkSurfaceCapabilitiesKHR PhysicalDeviceLoader::populateSurfaceCapabilities(const VkSurfaceKHR surface) const {
        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);
        return surfaceCapabilities;
    }

    bool PhysicalDeviceLoader::isDeviceExtensionEnabled(const std::string_view extension) const {
        return std::ranges::any_of(enabledDeviceExtensions,
                                   [&extension](const char *enabled) { return extension == enabled; });
    }

    void PhysicalDeviceLoader::init() {

        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        GLFWwindow *dummyWindow = glfwCreateWindow(1, 1, "", nullptr, nullptr);
        VkSurfaceKHR surface = VK_NULL_HANDLE;
        if (!dummyWindow ||
            glfwCreateWindowSurface(instance.getInstanceHandle(), dummyWindow, nullptr, &surface) != VK_SUCCESS) {
            throw exception_init("failed to create dummy window surface");
        }
        initToSuitablePhysicalDevice(surface);
        initToSuitableSurfaceFormat(surface);
        vkDestroySurfaceKHR(instance.getInstanceHandle(), surface, nullptr);
        glfwDestroyWindow(dummyWindow);
        glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);

        if (physicalDevice == nullptr) {
            throw exception_init("No suitable physical device found");
        }
    }

    void PhysicalDeviceLoader::cleanup() {
        // nothing to do
    }

    void PhysicalDeviceLoader::initToSuitablePhysicalDevice(const VkSurfaceKHR surface) {
        uint32_t physicalDeviceCount = 0;
        vkEnumeratePhysicalDevices(instance.getInstanceHandle(), &physicalDeviceCount, nullptr);
        std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
        vkEnumeratePhysicalDevices(instance.getInstanceHandle(), &physicalDeviceCount, physicalDevices.data());
        const auto &info = instance.getApplicationCreateInfo();
        VkPhysicalDevice best = VK_NULL_HANDLE;
        uint32_t bestRank = UINT32_MAX;
        for (const auto pd: physicalDevices) {
            if (!PhysicalDeviceUtils::isDeviceSuitable(pd, info.deviceExtensions, surface, info.acceptedDeviceTypes)) {
                continue;
            }
            // strictly better only: among equal ranks the first enumerated device wins (original behaviour)
            if (const uint32_t rank = PhysicalDeviceUtils::rankDeviceType(pd, info.acceptedDeviceTypes); rank < bestRank) {
                best = pd;
                bestRank = rank;
            }
        }
        if (best == VK_NULL_HANDLE) {
            throw exception_init("no such suitable device found");
        }
        physicalDevice = best;
        vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
        vkGetPhysicalDeviceMemoryProperties(physicalDevice, &physicalDeviceMemoryProperties);
        vkGetPhysicalDeviceFeatures(physicalDevice, &physicalDeviceFeatures);
        queueFamilyIndices = PhysicalDeviceUtils::findQueueFamilies(physicalDevice, surface);
        enabledDeviceExtensions = info.deviceExtensions;
        for (const char *extension: info.optionalDeviceExtensions) {
            if (PhysicalDeviceUtils::checkDeviceExtensionSupport(physicalDevice, {extension}))
                enabledDeviceExtensions.push_back(extension);
        }
    }


    void PhysicalDeviceLoader::initToSuitableSurfaceFormat(const VkSurfaceKHR surface) {
        uint32_t cnt;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &cnt, nullptr);
        surfaceFormats = std::vector<VkSurfaceFormatKHR>(cnt);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &cnt, surfaceFormats.data());

        std::unordered_set<VkFormat> availableFormats;
        for (const auto &[format, colorSpace]: surfaceFormats) {
            availableFormats.insert(format);
        }
        if (availableFormats.contains(VK_FORMAT_UNDEFINED)) {
            primarySurfaceFormat = VK_FORMAT_R8G8B8A8_UNORM;
            return;
        }

        if (availableFormats.contains(VK_FORMAT_R8G8B8A8_UNORM)) {
            primarySurfaceFormat = VK_FORMAT_R8G8B8A8_UNORM;
            logger::log("Selected Surface Format : VK_FORMAT_R8G8B8A8_UNORM");
            return;
        }

        if (availableFormats.contains(VK_FORMAT_R8G8B8A8_SRGB)) {
            primarySurfaceFormat = VK_FORMAT_R8G8B8A8_SRGB;
            logger::log("Selected Surface Format : VK_FORMAT_R8G8B8A8_SRGB");
            return;
        }

        if (availableFormats.contains(VK_FORMAT_B8G8R8A8_UNORM)) {
            primarySurfaceFormat = VK_FORMAT_B8G8R8A8_UNORM;
            logger::log("Selected Surface Format : VK_FORMAT_B8G8R8A8_UNORM");
            return;
        }

        if (availableFormats.contains(VK_FORMAT_B8G8R8A8_SRGB)) {
            primarySurfaceFormat = VK_FORMAT_B8G8R8A8_SRGB;
            logger::log("Selected Surface Format : VK_FORMAT_B8G8R8A8_SRGB");
            return;
        }

        throw exception_init("no suitable surface format are found");
    }
} // namespace merutilm::vkh
