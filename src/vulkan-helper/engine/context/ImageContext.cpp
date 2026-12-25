//
// Created by Merutilm on 2026-02-03.
// Modified by Claude Opus 5.6 on 2026-12-26.
//
#include <vulkan-helper/engine/context/ImageContext.hpp>

#include "vulkan-helper/util/Constants.hpp"
namespace merutilm::vkh {
    ImageContext ImageContext::createContext(Core &core, const ImageInitInfo &imageInitInfo) {
        ImageContext result = {};
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        const VkImageCreateInfo createInfo = BufferImageUtils::genImageCreateInfo(imageInitInfo);
        const MemoryAllocator &allocator = core.getMemoryAllocator();
        allocator.createImage(createInfo, imageInitInfo.properties, &result.image, &result.allocation, &result.capacity);
        result.imageMemory = allocator.getDeviceMemory(result.allocation);
        BufferImageUtils::createImageView(device, result.image, imageInitInfo.imageViewType, imageInitInfo.imageFormat,
                                          &result.imageView, imageInitInfo.arrayLayers);
        if (createInfo.mipLevels == 1) {
            result.mipmappedImageView = result.imageView;
        } else {
            BufferImageUtils::createImageView(device, result.image, imageInitInfo.imageViewType,
                                              imageInitInfo.imageFormat, &result.mipmappedImageView,
                                              imageInitInfo.arrayLayers, createInfo.mipLevels);
        }
        result.imageFormat = imageInitInfo.imageFormat;
        result.aspect = BufferImageUtils::getAspectMask(result.imageFormat);
        result.extent = {imageInitInfo.extent.width, imageInitInfo.extent.height};
        return result;
    }

    MultiframeImageContext ImageContext::createMultiframeContext(Core &core, const ImageInitInfo &imageInitInfo) {
        std::vector<ImageContext> result(Constants::MAX_FRAMES_IN_FLIGHT);
        for (ImageContext &ic: result) {
            ic = createContext(core, imageInitInfo);
        }

        return result;
    }

    void ImageContext::destroyContext(Core &core, const ImageContext &imgCtx) {
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        vkDestroyImageView(device, imgCtx.imageView, nullptr);
        if (imgCtx.mipmappedImageView != imgCtx.imageView) {
            vkDestroyImageView(device, imgCtx.mipmappedImageView, nullptr);
        }
        core.getMemoryAllocator().destroyImage(imgCtx.image, imgCtx.allocation);
    }

    void ImageContext::destroyContext(Core &core, const MultiframeImageContext &imgCtx) {
        for (const auto &ctx: imgCtx) {
            destroyContext(core, ctx);
        }
    }

    MultiframeImageContext ImageContext::fromSwapchain(Core &core, const Swapchain &swapchain) {
        const auto images = swapchain.getSwapchainImages();
        const auto imageViews = swapchain.getSwapchainImageViews();
        const auto extent = swapchain.getSwapchainExtent();

        std::vector<ImageContext> result(swapchain.imageCount());

        for (uint32_t i = 0; i < result.size(); ++i) {
            result[i].image = images[i];
            result[i].imageFormat = core.getPhysicalDeviceLoader().getPrimarySurfaceFormat(),
            result[i].aspect = BufferImageUtils::getAspectMask(result[i].imageFormat);
            result[i].imageMemory = VK_NULL_HANDLE;
            result[i].imageView = imageViews[i];
            result[i].mipmappedImageView = imageViews[i];
            result[i].extent = extent;
            result[i].capacity = 0;
        }
        return result;
    }
} // namespace merutilm::vkh
