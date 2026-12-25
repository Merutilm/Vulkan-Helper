//
// Created by Merutilm on 8/21/26.
// Modified by Claude Opus 5.6 on 2026-12-26.
//
#pragma once
#include <vector>
#include "vulkan/vulkan.h"

namespace merutilm::vkh {
    struct GraphicsPipelineConfiguration {
        std::vector<std::vector<VkPipelineShaderStageCreateInfo>> shaderStageCreateInfos;
        VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo;
        VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo;
        VkPipelineTessellationStateCreateInfo tessellationStateCreateInfo;
        VkPipelineViewportStateCreateInfo viewportStateCreateInfo;
        VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo;
        VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo;
        VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo;
        VkPipelineColorBlendAttachmentState colorBlendAttachmentState;
        std::vector<VkPipelineColorBlendAttachmentState> colorBlendAttachmentStates; // one per color attachment
        VkPipelineColorBlendStateCreateInfo colorBlendStateCreateInfo;
        std::vector<VkSpecializationInfo> specializationInfos;

        std::vector<VkDynamicState> dynamicStates;
        VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo;
    };
} // namespace merutilm::vkh
