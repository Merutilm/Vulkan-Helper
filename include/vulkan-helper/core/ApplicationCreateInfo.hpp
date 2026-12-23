//
// Created by Merutilm on 10/8/26.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once
#include <cstdint>
#include <vector>
#include "DeviceFeatureRequest.hpp"
namespace merutilm::vkh {
    struct ApplicationCreateInfo {
        uint32_t version;
        std::vector<const char *> instanceExtensions;
        std::vector<const char *> deviceExtensions;
        DeviceFeatureRequest deviceFeatures = {};
        /**
         * Accepted physical device types, in order of preference (the first suitable device of the best-ranked type
         * wins). Default keeps the original policy: discrete GPUs only.
         */
        std::vector<VkPhysicalDeviceType> acceptedDeviceTypes = {VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU};
        /** Enabled only if the device supports it. The device is available even if it does not support them. */
        std::vector<const char *> optionalDeviceExtensions = {};
    };
}
