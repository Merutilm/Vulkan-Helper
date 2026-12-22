//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include <optional>
#include <vulkan/vulkan.h>

namespace merutilm::vkh {

    /**
     * Extension / core feature structures to enable on device creation.
     * Fill only the VkBool32 members you want; sType and pNext are overwritten by LogicalDevice.
     * Every requested feature is validated against the physical device before vkCreateDevice.
     * VkPhysicalDeviceFeatures (1.0) is still enabled as "all supported" like before.
     */
    struct DeviceFeatureRequest {
        std::optional<VkPhysicalDeviceVulkan11Features> vulkan11 = std::nullopt;
        std::optional<VkPhysicalDeviceVulkan12Features> vulkan12 = std::nullopt;
        std::optional<VkPhysicalDeviceVulkan13Features> vulkan13 = std::nullopt;
        std::optional<VkPhysicalDeviceAccelerationStructureFeaturesKHR> accelerationStructure = std::nullopt;
        std::optional<VkPhysicalDeviceRayQueryFeaturesKHR> rayQuery = std::nullopt;

        [[nodiscard]] bool requestsBufferDeviceAddress() const {
            return vulkan12.has_value() && vulkan12->bufferDeviceAddress == VK_TRUE;
        }
    };
} // namespace merutilm::vkh
