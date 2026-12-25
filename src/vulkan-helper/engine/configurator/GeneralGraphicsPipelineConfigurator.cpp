//
// Created by Merutilm on 2025-07-18.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/engine/configurator/GeneralGraphicsPipelineConfigurator.hpp>
#include <vulkan-helper/engine/pipeline/GraphicsPipeline.hpp>

namespace merutilm::vkh {


    void GeneralGraphicsPipelineConfigurator::configure(RenderPass *rp, uint32_t subpass) {
        PipelineManager pipelineManager = createPipelineManager({&vertexShader, &fragmentShader});

        HostDataObjectManager vertManager{};
        HostDataObjectManager indexManager{};
        configureVertexBuffer(vertManager);
        configureIndexBuffer(indexManager);

        vertexBuffer.emplace(wc.core, std::move(vertManager), BufferLocalization::BIDIRECTIONAL, true);
        indexBuffer.emplace(wc.core, std::move(indexManager), BufferLocalization::BIDIRECTIONAL, true);



        createPipeline(std::move(pipelineManager), rp, subpass);
    }
} // namespace merutilm::vkh
