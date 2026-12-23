//
// Created by Merutilm on 10/8/26.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once
#include <cstdint>
#include <vector>
namespace merutilm::vkh {
    struct ApplicationCreateInfo {
        uint32_t version;
        std::vector<const char *> instanceExtensions;
        std::vector<const char *> deviceExtensions;
        /** Enabled only if the device supports it. The device is available even if it does not support them. */
        std::vector<const char *> optionalDeviceExtensions = {};
    };
}