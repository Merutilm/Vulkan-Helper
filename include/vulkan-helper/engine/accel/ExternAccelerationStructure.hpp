//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include <vulkan-helper/base/pch.hpp>
#include <vulkan-helper/handle/Handler.hpp>

namespace merutilm::vkh {

    /**
     * Descriptor element for an acceleration structure owned elsewhere (like ExternShaderStorage).
     * One handle for every frame, or one per frame in flight (handles[frameIndex]), e.g. a TLAS rebuilt each frame.
     * Handles must be valid when the descriptor is written (no nullDescriptor).
     */
    struct ExternAccelerationStructure final : Handler {
        std::vector<VkAccelerationStructureKHR> handles;

        explicit ExternAccelerationStructure(std::vector<VkAccelerationStructureKHR> handles = {VK_NULL_HANDLE}) :
            handles(std::move(handles)) {
            ExternAccelerationStructure::init();
        }

        ~ExternAccelerationStructure() override { ExternAccelerationStructure::cleanup(); }

        ExternAccelerationStructure(const ExternAccelerationStructure &) = delete;

        ExternAccelerationStructure &operator=(const ExternAccelerationStructure &) = delete;

        ExternAccelerationStructure(ExternAccelerationStructure &&) = delete;

        ExternAccelerationStructure &operator=(ExternAccelerationStructure &&) = delete;

        [[nodiscard]] VkAccelerationStructureKHR get(const uint32_t frameIndex) const {
            return handles.size() == 1 ? handles[0] : handles.at(frameIndex);
        }

    protected:
        void init() override {}

        void cleanup() override {}
    };
} // namespace merutilm::vkh
