//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#include <vulkan-helper/engine/configurator/BufferlessGraphicsPipelineConfigurator.hpp>
#include <vulkan-helper/engine/pipeline/GraphicsPipeline.hpp>
#include <vulkan-helper/engine/repo/GlobalPipelineLayoutRepo.hpp>

namespace merutilm::vkh {

    void BufferlessGraphicsPipelineConfigurator::configure(RenderPass *rp, const uint32_t subpass) {
        PipelineLayoutManager pipelineLayoutManager{};

        std::vector<Descriptor *> descriptors = {};
        configureDescriptors(descriptors);
        for (const auto descriptor: descriptors) {
            pipelineLayoutManager.appendDescriptorSetLayout(&descriptor->getLayout());
        }
        configurePushConstant(pipelineLayoutManager);

        PipelineLayout &pipelineLayout = engine.getGlobalRepositories().getRepository<GlobalPipelineLayoutRepo>()->pick(
                std::move(pipelineLayoutManager));

        PipelineManager pipelineManager(pipelineLayout, createSpecializationInfo());
        pipelineManager.attachDescriptor(std::move(descriptors));
        pipelineManager.attachShader(&vertexShader);
        pipelineManager.attachShader(&fragmentShader);

        createPipeline(std::move(pipelineManager), rp, subpass);
    }

    std::vector<VkGraphicsPipelineCreateInfo> BufferlessGraphicsPipelineConfigurator::generatePipelineInfo(
            const PipelineManager &pipelineManager, RenderPass *rp, const uint32_t subpass,
            GraphicsPipelineConfiguration &pipelineConfiguration) {
        const RasterOptions options = getRasterOptions();
        const auto &modules = pipelineManager.shaderModules;
        const std::vector<VkSpecializationInfo> specializationInfos = pipelineManager.specialization.buildSpecializationInfo();
        const bool useSpecialization = !pipelineManager.specialization.isEmpty();
        const size_t variants = useSpecialization ? specializationInfos.size() : 1;

        // specialization data must outlive the create infos: keep it in the configuration
        pipelineConfiguration.specializationInfos = specializationInfos;
        pipelineConfiguration.shaderStageCreateInfos.resize(variants);
        for (size_t v = 0; v < variants; ++v) {
            pipelineConfiguration.shaderStageCreateInfos[v].resize(modules.size());
            for (size_t i = 0; i < modules.size(); ++i) {
                pipelineConfiguration.shaderStageCreateInfos[v][i] = {
                        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                        .pNext = nullptr,
                        .flags = 0,
                        .stage = modules[i]->getShaderStage(),
                        .module = modules[i]->getShaderModuleHandle(),
                        .pName = "main",
                        .pSpecializationInfo = useSpecialization ? &pipelineConfiguration.specializationInfos[v] : nullptr};
            }
        }

        pipelineConfiguration.vertexInputStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .vertexBindingDescriptionCount = 0,
                .pVertexBindingDescriptions = nullptr,
                .vertexAttributeDescriptionCount = 0,
                .pVertexAttributeDescriptions = nullptr};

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
                .depthClampEnable = VK_FALSE,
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
        colorBlendAttachmentStates.assign(options.colorAttachmentCount, pipelineConfiguration.colorBlendAttachmentState);

        pipelineConfiguration.colorBlendStateCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .logicOpEnable = VK_FALSE,
                .logicOp = VK_LOGIC_OP_NO_OP,
                .attachmentCount = options.colorAttachmentCount,
                .pAttachments = colorBlendAttachmentStates.empty() ? nullptr : colorBlendAttachmentStates.data(),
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
