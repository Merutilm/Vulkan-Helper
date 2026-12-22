//
// Created by Merutilm on 2025-08-24.
//

#pragma once
#include <vulkan-helper/core/QueueFamilyIndices.hpp>
#include <vulkan-helper/hash/StringHasher.hpp>

namespace merutilm::vkh {
    struct PhysicalDeviceUtils {

        explicit PhysicalDeviceUtils() = delete;

        static bool isDeviceSuitable(VkPhysicalDevice physicalDevice, const std::vector<const char *> &extensions,
                                     VkSurfaceKHR surface,
                                     const std::vector<VkPhysicalDeviceType> &acceptedTypes = {
                                             VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU});

        /**
         * @return index of the device type in acceptedTypes (lower is better), or UINT32_MAX when not accepted
         */
        static uint32_t rankDeviceType(VkPhysicalDevice physicalDevice,
                                       const std::vector<VkPhysicalDeviceType> &acceptedTypes);

        static QueueFamilyIndices findQueueFamilies(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface);

        static bool checkDeviceExtensionSupport(VkPhysicalDevice physicalDevice,
                                                const std::vector<const char *> &extensions);

    };
}
