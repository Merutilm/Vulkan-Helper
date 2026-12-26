//
// Created by Merutilm on 2025-07-11.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#pragma once

#include <future>
#include <vulkan-helper/engine/manage/PipelineManager.hpp>
#include <vulkan-helper/handle/CoreHandler.hpp>
#include "PipelineSpecialization.hpp"

namespace merutilm::vkh {


    /**
     * The driver creates the pipelines on a worker thread (PipelineCompiler): the constructor returns before they exist,
     * and the first use of a handle waits for them.
     */
    struct Pipeline : CoreHandler {
        std::vector<VkPipeline> pipelines = {};
        PipelineLayout &pipelineLayout;
        const PipelineSpecialization specialization;
        const std::vector<Descriptor *> descriptors;
        const std::vector<ShaderModule *> shaderModules;
        std::shared_future<void> creation = {}; // set by init of the subclass

        explicit Pipeline(Core &core, PipelineManager &&pipelineManager);

        ~Pipeline() override;

        Pipeline(const Pipeline &) = delete;

        Pipeline &operator=(const Pipeline &) = delete;

        Pipeline(Pipeline &&) = delete;

        Pipeline &operator=(Pipeline &&) = delete;

        virtual void cmdBindAll(VkCommandBuffer cbh, uint32_t specializationIndex, uint32_t frameIndex,
                                DescIndexPicker &&descIndices = {}) const = 0;


        /** Blocks until the pipelines exist; throws what their creation threw. */
        void waitCreated() const { creation.get(); }

        /** Waits for the creation. */
        [[nodiscard]] VkPipeline getPipelineHandle(const uint32_t specializationID) const {
            waitCreated();
            return pipelines[specializationID];
        }

        [[nodiscard]] Descriptor &getDescriptor(const uint32_t setIndex) const {
            return *descriptors[setIndex];
        }

        [[nodiscard]] PipelineLayout &getLayout() const { return pipelineLayout; }

        [[nodiscard]] const std::vector<Descriptor *> &getDescriptors() const { return descriptors; }

        [[nodiscard]] const std::vector<ShaderModule *> &getShaderModules() const { return shaderModules; }


        [[nodiscard]] std::vector<VkDescriptorSet> enumerateDescriptorSets(uint32_t frameIndex, DescIndexPicker &&descIndices = {}) const;

    protected:
        /** Waits for the creation, whether it succeeds or not, then destroys the pipelines. */
        void cleanup() override;
    };
}
