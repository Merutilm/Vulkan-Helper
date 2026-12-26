//
// Created by Merutilm on 2025-07-13.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#pragma once
#include "ApplicationCreateInfo.hpp"
#include "Instance.hpp"
#include "LogicalDevice.hpp"
#include "MemoryAllocator.hpp"
#include "PhysicalDeviceLoader.hpp"
#include "PipelineCompiler.hpp"

namespace merutilm::vkh {
    class Core final : public Handler {
        Instance instance;
        PhysicalDeviceLoader physicalDevice;
        LogicalDevice logicalDevice;
        MemoryAllocator memoryAllocator;
        PipelineCompiler pipelineCompiler; // last: its threads end before the device

    public:
        explicit Core(const ApplicationCreateInfo &info);

        ~Core() override;

        Core(const Core &) = delete;

        Core &operator=(const Core &) = delete;

        Core(Core &&) = delete;

        Core &operator=(Core &&) = delete;

        [[nodiscard]] Instance & getInstance() { return instance; }

        [[nodiscard]] PhysicalDeviceLoader & getPhysicalDeviceLoader() { return physicalDevice; }

        [[nodiscard]] LogicalDevice & getLogicalDevice() { return logicalDevice; }

        [[nodiscard]] MemoryAllocator & getMemoryAllocator() { return memoryAllocator; }

        [[nodiscard]] PipelineCompiler & getPipelineCompiler() { return pipelineCompiler; }


    protected:
        void init() override;

        void cleanup() override;
    };


}
