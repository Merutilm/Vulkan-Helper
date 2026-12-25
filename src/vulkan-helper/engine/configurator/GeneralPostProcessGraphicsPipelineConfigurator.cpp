//
// Created by Merutilm on 2025-08-05.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/engine/configurator/GeneralPostProcessGraphicsPipelineConfigurator.hpp>

#include <vulkan-helper/engine/pipeline/GraphicsPipeline.hpp>
#include <vulkan-helper/engine/wrapped/Vertex.hpp>

#include "vulkan-helper/engine/wrapped/GraphicsPipelineConfiguration.hpp"

namespace merutilm::vkh {
    void GeneralPostProcessGraphicsPipelineConfigurator::cmdRender(const VkCommandBuffer cbh, const uint32_t frameIndex,
                                                                   DescIndexPicker &&descIndices) {
        pipeline->cmdBindAll(cbh, specializationIndex, frameIndex, std::move(descIndices));
        cmdPushAll(cbh);
        cmdDraw(cbh, frameIndex, 0);
    }


    void GeneralPostProcessGraphicsPipelineConfigurator::configureVertexBuffer(HostDataObjectManager &som) {}

    void GeneralPostProcessGraphicsPipelineConfigurator::configureIndexBuffer(HostDataObjectManager &som) {}

    std::vector<VkGraphicsPipelineCreateInfo> GeneralPostProcessGraphicsPipelineConfigurator::generatePipelineInfo(
            const PipelineManager &pipelineManager, RenderPass *rp, const uint32_t subpass,
            GraphicsPipelineConfiguration &pipelineConfiguration) {


        auto &vertInputAttributeDescription = getVertexBuffer().getVertexInputAttributeDescriptions();
        auto &vertBindingDescription = getVertexBuffer().getVertexInputBindingDescriptions();

        const VkPipelineVertexInputStateCreateInfo vertexInput = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .vertexBindingDescriptionCount = static_cast<uint32_t>(vertBindingDescription.size()),
                .pVertexBindingDescriptions = vertBindingDescription.data(),
                .vertexAttributeDescriptionCount = static_cast<uint32_t>(vertInputAttributeDescription.size()),
                .pVertexAttributeDescriptions = vertInputAttributeDescription.data(),
        };

        const RasterOptions options = {.cullMode = VK_CULL_MODE_BACK_BIT,
                                       .frontFace = VK_FRONT_FACE_CLOCKWISE,
                                       .depthClamp = true,
                                       .depthTest = false,
                                       .depthWrite = false,
                                       .blend = useAlphaBlending()};
        return GraphicsPipelineConfigurator::generatePipelineInfo(pipelineManager, rp, subpass, pipelineConfiguration,
                                                                  options, vertexInput);
    }
} // namespace merutilm::vkh
