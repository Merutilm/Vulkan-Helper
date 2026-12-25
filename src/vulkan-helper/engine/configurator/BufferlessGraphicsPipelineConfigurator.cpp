//
// Created by Claude Opus 5.5 on 2026-12-22.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/engine/configurator/BufferlessGraphicsPipelineConfigurator.hpp>

namespace merutilm::vkh {

    std::vector<VkGraphicsPipelineCreateInfo> BufferlessGraphicsPipelineConfigurator::generatePipelineInfo(
            const PipelineManager &pipelineManager, RenderPass *rp, const uint32_t subpass,
            GraphicsPipelineConfiguration &pipelineConfiguration) {
        constexpr VkPipelineVertexInputStateCreateInfo vertexInput = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .vertexBindingDescriptionCount = 0,
                .pVertexBindingDescriptions = nullptr,
                .vertexAttributeDescriptionCount = 0,
                .pVertexAttributeDescriptions = nullptr};
        return GraphicsPipelineConfigurator::generatePipelineInfo(pipelineManager, rp, subpass, pipelineConfiguration,
                                                                  getRasterOptions(), vertexInput);
    }
} // namespace merutilm::vkh
