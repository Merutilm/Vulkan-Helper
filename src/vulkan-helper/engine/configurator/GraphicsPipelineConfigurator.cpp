//
// Created by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/engine/configurator/GraphicsPipelineConfigurator.hpp>

namespace merutilm::vkh {

    void GraphicsPipelineConfigurator::configure(RenderPass *rp, const uint32_t subpass) {
        createPipeline(createPipelineManager({&vertexShader, &fragmentShader}), rp, subpass);
    }

    std::vector<VkGraphicsPipelineCreateInfo> GraphicsPipelineConfigurator::generatePipelineInfo(
            const PipelineManager &pipelineManager, const RenderPass *rp, const uint32_t subpass,
            GraphicsPipelineConfiguration &pipelineConfiguration, const RasterOptions &options,
            const VkPipelineVertexInputStateCreateInfo &vertexInput) {
        const auto &modules = pipelineManager.shaderModules;

        // specialization infos must outlive the create infos: keep them in the configuration
        pipelineConfiguration.specializationInfos = pipelineManager.specialization.buildSpecializationInfo();
        const size_t variants = pipelineConfiguration.specializationInfos.size();
        pipelineConfiguration.shaderStageCreateInfos.resize(variants);
        for (size_t v = 0; v < variants; ++v) {
            auto &stages = pipelineConfiguration.shaderStageCreateInfos[v];
            stages.reserve(modules.size());
            for (const auto module: modules) {
                stages.push_back({.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                                  .pNext = nullptr,
                                  .flags = 0,
                                  .stage = module->getShaderStage(),
                                  .module = module->getShaderModuleHandle(),
                                  .pName = "main",
                                  .pSpecializationInfo = pipelineManager.specialization.isEmpty()
                                                                 ? nullptr
                                                                 : &pipelineConfiguration.specializationInfos[v]});
            }
        }

        pipelineConfiguration.vertexInputStateCreateInfo = vertexInput;

        pipelineConfiguration.inputAssemblyStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .topology = options.topology,
                .primitiveRestartEnable = VK_FALSE};

        pipelineConfiguration.viewportStateCreateInfo = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
                                                         .pNext = nullptr,
                                                         .flags = 0,
                                                         .viewportCount = 1,
                                                         .pViewports = nullptr,
                                                         .scissorCount = 1,
                                                         .pScissors = nullptr};

        pipelineConfiguration.rasterizationStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .depthClampEnable = options.depthClamp ? VK_TRUE : VK_FALSE,
                .rasterizerDiscardEnable = VK_FALSE,
                .polygonMode = options.polygonMode,
                .cullMode = options.cullMode,
                .frontFace = options.frontFace,
                .depthBiasEnable = VK_FALSE,
                .depthBiasConstantFactor = 0,
                .depthBiasClamp = 0,
                .depthBiasSlopeFactor = 0,
                .lineWidth = 1};

        pipelineConfiguration.multisampleStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
                .sampleShadingEnable = VK_FALSE,
                .minSampleShading = 1,
                .pSampleMask = nullptr,
                .alphaToCoverageEnable = VK_FALSE,
                .alphaToOneEnable = VK_FALSE};

        pipelineConfiguration.depthStencilStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .depthTestEnable = options.depthTest ? VK_TRUE : VK_FALSE,
                .depthWriteEnable = options.depthWrite ? VK_TRUE : VK_FALSE,
                .depthCompareOp = options.depthCompareOp,
                .depthBoundsTestEnable = VK_FALSE,
                .stencilTestEnable = VK_FALSE,
                .front = {},
                .back = {},
                .minDepthBounds = 0,
                .maxDepthBounds = 1};

        pipelineConfiguration.colorBlendAttachmentState = {
                .blendEnable = options.blend ? VK_TRUE : VK_FALSE,
                .srcColorBlendFactor = options.additive ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorBlendFactor = options.additive ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = options.additive ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = options.additive ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ZERO,
                .alphaBlendOp = VK_BLEND_OP_ADD,
                .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                                  VK_COLOR_COMPONENT_A_BIT};
        pipelineConfiguration.colorBlendAttachmentStates.assign(options.colorAttachmentCount,
                                                                pipelineConfiguration.colorBlendAttachmentState);

        pipelineConfiguration.colorBlendStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .logicOpEnable = VK_FALSE,
                .logicOp = VK_LOGIC_OP_NO_OP,
                .attachmentCount = options.colorAttachmentCount,
                .pAttachments = pipelineConfiguration.colorBlendAttachmentStates.data(),
                .blendConstants = {0, 0, 0, 0}};

        pipelineConfiguration.dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        pipelineConfiguration.dynamicStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .dynamicStateCount = static_cast<uint32_t>(pipelineConfiguration.dynamicStates.size()),
                .pDynamicStates = pipelineConfiguration.dynamicStates.data()};

        std::vector<VkGraphicsPipelineCreateInfo> result(variants);
        for (size_t v = 0; v < variants; ++v) {
            result[v] = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
                         .pNext = nullptr,
                         .flags = 0,
                         .stageCount = static_cast<uint32_t>(pipelineConfiguration.shaderStageCreateInfos[v].size()),
                         .pStages = pipelineConfiguration.shaderStageCreateInfos[v].data(),
                         .pVertexInputState = &pipelineConfiguration.vertexInputStateCreateInfo,
                         .pInputAssemblyState = &pipelineConfiguration.inputAssemblyStateCreateInfo,
                         .pTessellationState = nullptr,
                         .pViewportState = &pipelineConfiguration.viewportStateCreateInfo,
                         .pRasterizationState = &pipelineConfiguration.rasterizationStateCreateInfo,
                         .pMultisampleState = &pipelineConfiguration.multisampleStateCreateInfo,
                         .pDepthStencilState = &pipelineConfiguration.depthStencilStateCreateInfo,
                         .pColorBlendState = &pipelineConfiguration.colorBlendStateCreateInfo,
                         .pDynamicState = &pipelineConfiguration.dynamicStateCreateInfo,
                         .layout = pipelineManager.layout->getLayoutHandle(),
                         .renderPass = rp->getRenderPassHandle(),
                         .subpass = subpass,
                         .basePipelineHandle = VK_NULL_HANDLE,
                         .basePipelineIndex = -1};
        }
        return result;
    }
} // namespace merutilm::vkh
