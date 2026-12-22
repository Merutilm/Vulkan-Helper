//
// Created by Merutilm on 2025-09-05.
// Modified by Claude Opus 5.6 on 2026-12-23.
//



#pragma once
#include <vulkan-helper/base/pch.hpp>
#include <vulkan-helper/engine/wrapped/BufferLocalization.hpp>

namespace merutilm::vkh {
    struct BufferInitInfo {
        VkDeviceSize size;
        VkBufferUsageFlags usage;
        VkMemoryPropertyFlags properties;
        BufferLocalization localization = BufferLocalization::ALWAYS_EXPOSED;
    };


}
