//
// Created by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/engine/configurator/PipelineConfigurator.hpp>
#include <vulkan-helper/engine/repo/GlobalPipelineLayoutRepo.hpp>

namespace merutilm::vkh {

    PipelineManager PipelineConfigurator::createPipelineManager(const std::vector<ShaderModule *> &shaders) {
        PipelineLayoutManager pipelineLayoutManager{};

        std::vector<Descriptor *> descriptors = {};
        configureDescriptors(descriptors);

        for (const auto descriptor: descriptors) {
            pipelineLayoutManager.appendDescriptorSetLayout(&descriptor->getLayout());
        }

        configurePushConstant(pipelineLayoutManager);
        PipelineLayout &pipelineLayout = pickFromGlobalRepository<GlobalPipelineLayoutRepo, PipelineLayout &>(
                std::move(pipelineLayoutManager));

        PipelineManager pipelineManager(pipelineLayout, createSpecializationInfo());
        pipelineManager.attachDescriptor(std::move(descriptors));
        for (const auto shader: shaders) {
            pipelineManager.attachShader(shader);
        }
        return pipelineManager;
    }
} // namespace merutilm::vkh
