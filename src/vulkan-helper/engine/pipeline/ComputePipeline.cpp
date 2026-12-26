//
// Created by Merutilm on 2025-08-27.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/engine/pipeline/ComputePipeline.hpp>

namespace merutilm::vkh {
    ComputePipeline::ComputePipeline(Core &core, PipelineManager &&pipelineManager,
                                     std::vector<VkComputePipelineCreateInfo> &&createInfos,
                                     std::vector<VkSpecializationInfo> &&specializationInfos) :
        Pipeline(core, std::move(pipelineManager)), createInfos(std::move(createInfos)),
        specializationInfos(std::move(specializationInfos)) {
        ComputePipeline::init();
    }

    ComputePipeline::~ComputePipeline() { ComputePipeline::cleanup(); }


    void ComputePipeline::cmdBindAll(const VkCommandBuffer cbh, const uint32_t specializationIndex,
                                     const uint32_t frameIndex, DescIndexPicker &&descIndices) const {
        const auto sets = enumerateDescriptorSets(frameIndex, std::move(descIndices));
        vkCmdBindPipeline(cbh, VK_PIPELINE_BIND_POINT_COMPUTE, getPipelineHandle(specializationIndex));
        if (sets.size() > 0) {
            vkCmdBindDescriptorSets(cbh, VK_PIPELINE_BIND_POINT_COMPUTE, getLayout().getLayoutHandle(), 0,
                                    static_cast<uint32_t>(sets.size()), sets.data(), 0, nullptr);
        }
    }


    void ComputePipeline::init() {
        pipelines.resize(createInfos.size());
        creation = core.getPipelineCompiler().submit([this] {
            if (vkCreateComputePipelines(core.getLogicalDevice().getLogicalDeviceHandle(), nullptr,
                                         static_cast<uint32_t>(createInfos.size()), createInfos.data(), nullptr,
                                         pipelines.data()) != VK_SUCCESS) {
                throw exception_init("Failed to create compute pipeline!");
            }
            createInfos.clear();
            specializationInfos.clear();
        });
    }
} // namespace merutilm::vkh
