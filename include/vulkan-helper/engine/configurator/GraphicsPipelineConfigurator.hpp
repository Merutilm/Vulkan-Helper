//
// Created by Merutilm on 2025-08-09.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#pragma once
#include <vulkan-helper/engine/buffer/IndexBuffer.hpp>
#include <vulkan-helper/engine/buffer/VertexBuffer.hpp>
#include <vulkan-helper/engine/configurator/PipelineConfigurator.hpp>

#include "vulkan-helper/engine/pipeline/GraphicsPipeline.hpp"
#include "vulkan-helper/engine/wrapped/GraphicsPipelineConfiguration.hpp"

namespace merutilm::vkh {
    struct GraphicsPipelineConfigurator : PipelineConfigurator {

        /** Fixed-function state of the common generatePipelineInfo. */
        struct RasterOptions {
            VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            VkCullModeFlags cullMode = VK_CULL_MODE_NONE;
            VkFrontFace frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
            VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
            bool depthClamp = false;
            bool depthTest = true;
            bool depthWrite = true;
            VkCompareOp depthCompareOp = VK_COMPARE_OP_LESS;
            bool blend = false;    // alpha blending (src alpha, one minus src alpha)
            bool additive = false; // with blend: src * 1 + dst * 1 (alpha kept), for glows and particles
            uint32_t colorAttachmentCount = 1;
        };

        ShaderModule &vertexShader;
        ShaderModule &fragmentShader;

        explicit GraphicsPipelineConfigurator(Engine &engine, WindowContext &wc,
                                              const std::string &vertName, const std::string &fragName) :
            PipelineConfigurator(engine, wc),
            vertexShader(pickFromGlobalRepository<GlobalShaderModuleRepo, ShaderModule &>(vertName)),
            fragmentShader(pickFromGlobalRepository<GlobalShaderModuleRepo, ShaderModule &>(fragName)) {}

        ~GraphicsPipelineConfigurator() override = default;

        GraphicsPipelineConfigurator(const GraphicsPipelineConfigurator &) = delete;

        GraphicsPipelineConfigurator(GraphicsPipelineConfigurator &&) = delete;

        GraphicsPipelineConfigurator &operator=(const GraphicsPipelineConfigurator &) = delete;

        GraphicsPipelineConfigurator &operator=(GraphicsPipelineConfigurator &&) = delete;

        /** Creates the pipeline with the vertex and fragment shaders. */
        void configure(RenderPass *rp, uint32_t subpass) override;

    protected:

        virtual void configureVertexBuffer(HostDataObjectManager &som) = 0;

        virtual void configureIndexBuffer(HostDataObjectManager &som) = 0;

        [[nodiscard]] virtual VertexBuffer &getVertexBuffer() = 0;

        [[nodiscard]] virtual IndexBuffer &getIndexBuffer() = 0;

        [[nodiscard]] virtual std::vector<VkGraphicsPipelineCreateInfo> generatePipelineInfo(const PipelineManager &pipelineManager, RenderPass *rp, uint32_t subpass,
                             GraphicsPipelineConfiguration &pipelineConfiguration) = 0;

        /**
         * Common body for the overrides: fills pipelineConfiguration from the options and the vertex input, and returns
         * one create info per specialization. They point into pipelineConfiguration, which must outlive them.
         */
        [[nodiscard]] static std::vector<VkGraphicsPipelineCreateInfo>
        generatePipelineInfo(const PipelineManager &pipelineManager, const RenderPass *rp, uint32_t subpass,
                             GraphicsPipelineConfiguration &pipelineConfiguration, const RasterOptions &options,
                             const VkPipelineVertexInputStateCreateInfo &vertexInput);

        void cmdDraw(VkCommandBuffer cbh, uint32_t frameIndex, uint32_t indexVarTarget, uint32_t instanceCount = 1,
                     uint32_t firstInstance = 0);

        // ---- draw helpers that do not depend on the configurator's own vertex / index buffer ----

        static void cmdDrawNonIndexed(const VkCommandBuffer cbh, const uint32_t vertexCount,
                                      const uint32_t instanceCount = 1, const uint32_t firstVertex = 0,
                                      const uint32_t firstInstance = 0) {
            vkCmdDraw(cbh, vertexCount, instanceCount, firstVertex, firstInstance);
        }

        static void cmdBindIndexBuffer(const VkCommandBuffer cbh, const BufferContext &indexBuffer,
                                       const VkDeviceSize offset = 0,
                                       const VkIndexType indexType = VK_INDEX_TYPE_UINT32) {
            vkCmdBindIndexBuffer(cbh, indexBuffer.buffer, offset, indexType);
        }

        /**
         * Reads drawCount VkDrawIndirectCommand from buffer. The writer must be synchronized with
         * dst stage DRAW_INDIRECT / dst access INDIRECT_COMMAND_READ.
         */
        static void cmdDrawIndirect(const VkCommandBuffer cbh, const BufferContext &buffer, const VkDeviceSize offset,
                                    const uint32_t drawCount = 1,
                                    const uint32_t stride = sizeof(VkDrawIndirectCommand)) {
            vkCmdDrawIndirect(cbh, buffer.buffer, offset, drawCount, stride);
        }

        static void cmdDrawIndexedIndirect(const VkCommandBuffer cbh, const BufferContext &buffer,
                                           const VkDeviceSize offset, const uint32_t drawCount = 1,
                                           const uint32_t stride = sizeof(VkDrawIndexedIndirectCommand)) {
            vkCmdDrawIndexedIndirect(cbh, buffer.buffer, offset, drawCount, stride);
        }

        /**
         * Draw count read on the GPU (core in Vulkan 1.2; requires Vulkan12Features::drawIndirectCount).
         */
        static void cmdDrawIndirectCount(const VkCommandBuffer cbh, const BufferContext &buffer,
                                         const VkDeviceSize offset, const BufferContext &countBuffer,
                                         const VkDeviceSize countOffset, const uint32_t maxDrawCount,
                                         const uint32_t stride = sizeof(VkDrawIndirectCommand)) {
            vkCmdDrawIndirectCount(cbh, buffer.buffer, offset, countBuffer.buffer, countOffset, maxDrawCount, stride);
        }

        static void cmdDrawIndexedIndirectCount(const VkCommandBuffer cbh, const BufferContext &buffer,
                                                const VkDeviceSize offset, const BufferContext &countBuffer,
                                                const VkDeviceSize countOffset, const uint32_t maxDrawCount,
                                                const uint32_t stride = sizeof(VkDrawIndexedIndirectCommand)) {
            vkCmdDrawIndexedIndirectCount(cbh, buffer.buffer, offset, countBuffer.buffer, countOffset, maxDrawCount,
                                          stride);
        }

        void createPipeline(PipelineManager &&pipelineManager, RenderPass *rp, uint32_t subpass);
    };

    inline void GraphicsPipelineConfigurator::cmdDraw(const VkCommandBuffer cbh, const uint32_t frameIndex,
                                                      const uint32_t indexVarTarget, const uint32_t instanceCount,
                                                      const uint32_t firstInstance) {

        const VkBuffer vertexBufferHandle = getVertexBuffer().isMultiframe()
                                                    ? getVertexBuffer().getBufferContextMF(frameIndex).buffer
                                                    : getVertexBuffer().getBufferContext().buffer;
        const VkBuffer indexBufferHandle = getIndexBuffer().isMultiframe()
                                                   ? getIndexBuffer().getBufferContextMF(frameIndex).buffer
                                                   : getIndexBuffer().getBufferContext().buffer;
        constexpr VkDeviceSize vertexBufferOffset = 0;
        {
            vkCmdBindVertexBuffers(cbh, 0, 1, &vertexBufferHandle, &vertexBufferOffset);
            vkCmdBindIndexBuffer(cbh, indexBufferHandle, getIndexBuffer().getHostObject().getOffset(indexVarTarget),
                                 VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(cbh, getIndexBuffer().getHostObject().getElementCount(indexVarTarget), instanceCount, 0, 0,
                             firstInstance);
        }
    }
    inline void GraphicsPipelineConfigurator::createPipeline(PipelineManager &&pipelineManager, RenderPass *rp,
                                                             const uint32_t subpass) {

        auto configuration = std::make_unique<GraphicsPipelineConfiguration>();
        std::vector<VkGraphicsPipelineCreateInfo> createInfo = generatePipelineInfo(pipelineManager, rp, subpass, *configuration);

        pipeline = std::make_unique<GraphicsPipeline>(wc.core, std::move(pipelineManager), std::move(createInfo),
                                                      std::move(configuration));
    }
} // namespace merutilm::vkh
