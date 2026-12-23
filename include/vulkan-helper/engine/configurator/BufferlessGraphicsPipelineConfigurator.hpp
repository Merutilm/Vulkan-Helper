//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include "GraphicsPipelineConfigurator.hpp"

namespace merutilm::vkh {

    /**
     * Graphics pipeline without vertex input state (vertex pulling).
     * Vertices are read in the vertex shader from SSBOs (gl_VertexIndex / gl_InstanceIndex), so a compute pass can
     * produce geometry and the draw can be issued with cmdDrawNonIndexed / cmdDrawIndirect* helpers.
     *
     * getVertexBuffer / getIndexBuffer are not available and throw; use the static draw helpers instead of cmdDraw.
     */
    struct BufferlessGraphicsPipelineConfigurator : GraphicsPipelineConfigurator {

        struct RasterOptions {
            VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
            VkCullModeFlags cullMode = VK_CULL_MODE_NONE;
            VkFrontFace frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
            VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
            bool depthTest = true;
            bool depthWrite = true;
            VkCompareOp depthCompareOp = VK_COMPARE_OP_LESS;
            bool blend = false;    // alpha blending (src alpha, one minus src alpha)
            bool additive = false; // with blend: src * 1 + dst * 1 (alpha kept), for glows and particles
            uint32_t colorAttachmentCount = 1;
        };

        explicit BufferlessGraphicsPipelineConfigurator(Engine &engine, WindowContext &wc, const std::string &vertName,
                                                        const std::string &fragName) :
            GraphicsPipelineConfigurator(engine, wc, vertName, fragName) {}

        ~BufferlessGraphicsPipelineConfigurator() override = default;

        BufferlessGraphicsPipelineConfigurator(const BufferlessGraphicsPipelineConfigurator &) = delete;

        BufferlessGraphicsPipelineConfigurator(BufferlessGraphicsPipelineConfigurator &&) = delete;

        BufferlessGraphicsPipelineConfigurator &operator=(const BufferlessGraphicsPipelineConfigurator &) = delete;

        BufferlessGraphicsPipelineConfigurator &operator=(BufferlessGraphicsPipelineConfigurator &&) = delete;

        void configure(RenderPass *rp, uint32_t subpass) override;

    protected:
        /**
         * Override to change the fixed-function state of the default generatePipelineInfo.
         */
        [[nodiscard]] virtual RasterOptions getRasterOptions() const { return {}; }

        [[nodiscard]] std::vector<VkGraphicsPipelineCreateInfo>
        generatePipelineInfo(const PipelineManager &pipelineManager, RenderPass *rp, uint32_t subpass,
                             GraphicsPipelineConfiguration &pipelineConfiguration) override;

        void configureVertexBuffer(HostDataObjectManager &) final {
            // no vertex input
        }

        void configureIndexBuffer(HostDataObjectManager &) final {
            // no index input
        }

        [[nodiscard]] VertexBuffer &getVertexBuffer() final {
            throw exception_invalid_state("bufferless pipeline has no vertex buffer");
        }

        [[nodiscard]] IndexBuffer &getIndexBuffer() final {
            throw exception_invalid_state("bufferless pipeline has no index buffer");
        }

    private:
        std::vector<VkPipelineColorBlendAttachmentState> colorBlendAttachmentStates = {};
    };
} // namespace merutilm::vkh
