//
// Created by Merutilm on 2025-08-27.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#pragma once
#include <vulkan-helper/engine/wrapped/GraphicsPipelineConfiguration.hpp>
#include "Pipeline.hpp"

namespace merutilm::vkh {
 
    class GraphicsPipeline final : public Pipeline {
        std::vector<VkGraphicsPipelineCreateInfo> createInfos;
        std::unique_ptr<GraphicsPipelineConfiguration> configuration; // the create infos point into it
    public:
        explicit GraphicsPipeline(Core &core, PipelineManager &&pipelineManager,
                                  std::vector<VkGraphicsPipelineCreateInfo> &&createInfos,
                                  std::unique_ptr<GraphicsPipelineConfiguration> &&configuration);

        ~GraphicsPipeline() override;

        GraphicsPipeline(const GraphicsPipeline &) = delete;

        GraphicsPipeline &operator=(const GraphicsPipeline &) = delete;

        GraphicsPipeline(GraphicsPipeline &&) = delete;

        GraphicsPipeline &operator=(GraphicsPipeline &&) = delete;

        void cmdBindAll(VkCommandBuffer cbh, uint32_t specializationIndex, uint32_t frameIndex,
                        DescIndexPicker &&descIndices) const override;

    protected:
        void init() override;
    };



}
