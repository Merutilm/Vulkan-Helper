//
// Created by Merutilm on 2025-09-07.
//

#include <vulkan-helper/engine/context/WindowContext.hpp>

#include <vulkan-helper/engine/repo/WindowLocalDescriptorRepo.hpp>
#include <vulkan-helper/util/PhysicalDeviceUtils.hpp>

#include "vulkan-helper/util/Constants.hpp"

namespace merutilm::vkh {
    WindowContext::WindowContext(Core &core, const uint32_t index, std::unique_ptr<PlatformWindow> &&window) :
        CoreHandler(core), attachmentIndex(index),  window(std::move(window)) {
        WindowContext::init();
    }

    WindowContext::~WindowContext() { WindowContext::cleanup(); }

    void WindowContext::init() {

        surface.emplace(core.getInstance(), window.get());
        if (!PhysicalDeviceUtils::isDeviceSuitable(core.getPhysicalDeviceLoader().getPhysicalDeviceHandle(), core.getInstance().getApplicationCreateInfo().deviceExtensions,
                                                   surface->getSurfaceHandle(),
                                                   core.getInstance().getApplicationCreateInfo().acceptedDeviceTypes)) {
            throw exception_invalid_args("Invalid window provided");
        }

        swapchain.emplace(core, *surface);
        windowLocalRepositories.emplace();
        configureRepositories();
        commandPool.emplace(core);
        commandBuffers.emplace(core, *commandPool);
        syncObject.emplace(core);
        for (uint32_t i = 0; i < Constants::MAX_FRAMES_IN_FLIGHT; i++) {
            syncObject->getWaitSemaphore(i).setWaitStageMask(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        }
        sharedImageContext.emplace(core);
    }

    void WindowContext::configureRepositories() {
        windowLocalRepositories->addRepository<WindowLocalDescriptorRepo>(core);
    }

    void WindowContext::cleanup() {
        renderContexts.clear();
        sharedImageContext.reset();
        syncObject.reset();
        commandBuffers.reset();
        commandPool.reset();
        windowLocalRepositories.reset();
        swapchain.reset();
        surface.reset();
        window.reset();
    }
} // namespace merutilm::vkh
