//
// Created by Merutilm on 2026-02-04.
//
#include <vulkan-helper/engine/context/RenderContext.hpp>
namespace merutilm::vkh {


    RenderContext::RenderContext(Core &core, const Swapchain &swapchain, std::function<VkExtent2D()> &&extentGetter, std::unique_ptr<RenderPassGraphGeneratorBase> &&renderPassGraphGenerator) :
        core(core), swapchain(swapchain), extentGetter(std::move(extentGetter)) {
        const VkExtent2D extent = this->extentGetter();
        this->renderPassGraphGenerator = std::move(renderPassGraphGenerator);
        this->renderPassGraphGenerator->configureAll();
        this->renderPass.emplace(core, this->renderPassGraphGenerator->rpm);
        this->renderPassGraphGenerator->createPipelines(&*this->renderPass);
        this->framebuffer.emplace(core, swapchain, *renderPass, extent);
    }

    void RenderContext::recreate() {
        framebuffer.reset();
        renderPass.reset();
        renderPassGraphGenerator->regenerate();
        renderPass.emplace(core, renderPassGraphGenerator->rpm);
        framebuffer.emplace(core, swapchain, *renderPass, extentGetter());
    }

}