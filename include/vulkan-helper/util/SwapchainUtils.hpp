//
// Created by Merutilm on 2025-07-26.
//

#pragma once
#include <vulkan-helper/engine/context/WindowContext.hpp>
#include <vulkan-helper/util/Constants.hpp>

namespace merutilm::vkh::SwapchainUtils {

    template<typename F>
        requires std::is_invocable_r_v<void, F, uint32_t>
    static void tryRenderFrame(WindowContext &wc, uint32_t *frameIndex, F &&renderer);

    static void changeFrameIndex(uint32_t *frameIndex);

    static uint32_t begin(WindowContext &wc, uint32_t frameIndex);

    static void end(WindowContext &wc, uint32_t frameIndex, uint32_t swapchainImageIndex);

    template<typename F>
        requires std::is_invocable_r_v<void, F, unsigned>
    void tryRenderFrame(WindowContext &wc, uint32_t *frameIndex, F &&renderer) {
        changeFrameIndex(frameIndex);
        auto swapchainImageIndex = begin(wc, *frameIndex);
        renderer(swapchainImageIndex);
        end(wc, *frameIndex, swapchainImageIndex);
    } // namespace merutilm::vkh



    inline void changeFrameIndex(uint32_t *frameIndex) {
        ++*frameIndex %= Constants::MAX_FRAMES_IN_FLIGHT;
    }

    inline uint32_t begin(WindowContext &wc, const uint32_t frameIndex) {
        const Swapchain &swapchain = wc.getSwapchain();
        const VkDevice device = wc.core.getLogicalDevice().getLogicalDeviceHandle();
        const VkSemaphore imageAvailableSemaphore = wc.getSyncObject().getWaitSemaphore(frameIndex).getSemaphoreHandle();
        const VkSwapchainKHR swapchainHandle = swapchain.getSwapchainHandle();


        wc.getSyncObject().getFence(frameIndex).waitAndReset();

        uint32_t swapchainImageIndex = 0;
        VkResult result;
        if ((result = vkAcquireNextImageKHR(device, swapchainHandle, UINT64_MAX, imageAvailableSemaphore, nullptr,
                                            &swapchainImageIndex)) != VK_SUCCESS) {
            throw exception_invalid_state("Failed to acquire swapchain image! " + std::to_string(result));
        }
        return swapchainImageIndex;
    }
    inline void end(WindowContext &wc, const uint32_t frameIndex, uint32_t swapchainImageIndex) {
        VkSwapchainKHR swapchainHandle = wc.getSwapchain().getSwapchainHandle();
        VkSemaphore renderFinishedSemaphore = wc.getSyncObject().getSignalSemaphore(frameIndex).getSemaphoreHandle();
        const VkPresentInfoKHR presentInfo = {.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                                              .pNext = nullptr,
                                              .waitSemaphoreCount = 1,
                                              .pWaitSemaphores = &renderFinishedSemaphore,
                                              .swapchainCount = 1,
                                              .pSwapchains = &swapchainHandle,
                                              .pImageIndices = &swapchainImageIndex,
                                              .pResults = nullptr};

        wc.core.getLogicalDevice().queuePresent(&presentInfo);
    }

}