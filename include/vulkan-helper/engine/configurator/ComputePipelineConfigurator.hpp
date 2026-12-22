//
// Created by Merutilm on 2025-08-28.
//

#pragma once
#include "PipelineConfigurator.hpp"

namespace merutilm::vkh {
    class ComputePipelineConfigurator : public PipelineConfigurator {
    public:
        /**
         * Dispatch source used by cmdRender.
         * EXTENT : ceil(extent / WORK_GROUP_SIZE) groups in x, y (legacy behaviour, shader local size 16x16)
         * GROUP_COUNT : explicit group count (x, y, z). The shader's local size is the caller's responsibility.
         * INDIRECT : VkDispatchIndirectCommand read from a buffer at execution time (written by a previous pass).
         */
        enum class DispatchMode { EXTENT, GROUP_COUNT, INDIRECT };

    protected:
        ShaderModule &computeShader;
        VkExtent2D extent = {};
        VkExtent3D groupCount = {1, 1, 1};
        VkBuffer indirectBuffer = VK_NULL_HANDLE;
        VkDeviceSize indirectOffset = 0;
        DispatchMode dispatchMode = DispatchMode::EXTENT;
        static constexpr uint32_t WORK_GROUP_SIZE = 16;

    public:
        explicit ComputePipelineConfigurator(Engine &engine, WindowContext &wc, const std::string &compName) :
            PipelineConfigurator(engine, wc),
            computeShader(pickFromGlobalRepository<GlobalShaderModuleRepo, ShaderModule &>(compName)) {}

        ~ComputePipelineConfigurator() override = default;

        ComputePipelineConfigurator(const ComputePipelineConfigurator &) = delete;

        ComputePipelineConfigurator &operator=(const ComputePipelineConfigurator &) = delete;

        ComputePipelineConfigurator(ComputePipelineConfigurator &&) = delete;

        ComputePipelineConfigurator &operator=(ComputePipelineConfigurator &&) = delete;

        template<typename F>
            requires std::is_base_of_v<ComputePipelineConfigurator, F>
        static F *createComputePipeline(std::vector<std::unique_ptr<PipelineConfigurator>> &configurators,
                                        Engine &engine, WindowContext &wc) {
            F *ptr = dynamic_cast<F *>(configurators.emplace_back(std::make_unique<F>(engine, wc)).get());
            ptr->configure(nullptr, UINT32_MAX); // unused parameters for compute pipelines
            return ptr;
        }

        void cmdRender(VkCommandBuffer cbh, uint32_t frameIndex,
                       DescIndexPicker &&descIndices) override;

        void setExtent(const VkExtent2D &newExtent) {
            this->extent = newExtent;
            dispatchMode = DispatchMode::EXTENT;
        }

        void setGroupCount(const VkExtent3D &newGroupCount) {
            if (newGroupCount.width == 0 || newGroupCount.height == 0 || newGroupCount.depth == 0) {
                throw exception_invalid_args("group count must be positive in every dimension");
            }
            this->groupCount = newGroupCount;
            dispatchMode = DispatchMode::GROUP_COUNT;
        }

        /**
         * @param buffer must be created with VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT. The caller must place a barrier
         * (dst stage DRAW_INDIRECT, dst access INDIRECT_COMMAND_READ) between the writer and this dispatch.
         */
        void setIndirect(const VkBuffer buffer, const VkDeviceSize offset) {
            if (offset % 4 != 0) {
                throw exception_invalid_args("indirect dispatch offset must be a multiple of 4");
            }
            indirectBuffer = buffer;
            indirectOffset = offset;
            dispatchMode = DispatchMode::INDIRECT;
        }

        [[nodiscard]] DispatchMode getDispatchMode() const { return dispatchMode; }

        void configure([[maybe_unused]] RenderPass *rp, [[maybe_unused]] uint32_t subpass) override;

    protected:
        void cmdDispatch(const VkCommandBuffer cbh) const {
            switch (dispatchMode) {
                case DispatchMode::EXTENT: {
                    const auto [width, height] = extent;
                    vkCmdDispatch(cbh, (width + WORK_GROUP_SIZE - 1) / WORK_GROUP_SIZE,
                                  (height + WORK_GROUP_SIZE - 1) / WORK_GROUP_SIZE, 1);
                    return;
                }
                case DispatchMode::GROUP_COUNT:
                    vkCmdDispatch(cbh, groupCount.width, groupCount.height, groupCount.depth);
                    return;
                case DispatchMode::INDIRECT:
                    if (indirectBuffer == VK_NULL_HANDLE) {
                        throw exception_invalid_state("indirect dispatch without buffer");
                    }
                    vkCmdDispatchIndirect(cbh, indirectBuffer, indirectOffset);
                    return;
            }
        }
    };
} // namespace merutilm::vkh
