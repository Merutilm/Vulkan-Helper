//
// Created by Merutilm on 2026-02-03.
//
#include <vulkan-helper/engine/context/ImageContext.hpp>

#include "vulkan-helper/util/Constants.hpp"
namespace merutilm::vkh {
    ImageContext ImageContext::createContext(Core &core, const ImageInitInfo &imageInitInfo) {
        ImageContext result = {};
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        const uint32_t mipLevels = BufferImageUtils::genMipLevels(imageInitInfo);
        const VkImageCreateInfo createInfo = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .imageType = imageInitInfo.imageType,
                .format = imageInitInfo.imageFormat,
                .extent = imageInitInfo.extent,
                .mipLevels = mipLevels,
                .arrayLayers = imageInitInfo.arrayLayers,
                .samples = imageInitInfo.samples,
                .tiling = imageInitInfo.imageTiling,
                .usage = imageInitInfo.usage,
                .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 0,
                .pQueueFamilyIndices = nullptr,
                .initialLayout = imageInitInfo.initialLayout,
        };
        const MemoryAllocator &allocator = core.getMemoryAllocator();
        allocator.createImage(createInfo, imageInitInfo.properties, &result.image, &result.allocation, &result.capacity);
        result.imageMemory = allocator.getDeviceMemory(result.allocation);
        BufferImageUtils::createImageView(device, result.image, imageInitInfo.imageViewType, imageInitInfo.imageFormat,
                                          &result.imageView, imageInitInfo.arrayLayers);
        if (mipLevels == 1) {
            result.mipmappedImageView = result.imageView;
        } else {
            BufferImageUtils::createMipmappedImageView(device, result.image, imageInitInfo.imageViewType,
                                                       imageInitInfo.imageFormat, mipLevels,
                                                       &result.mipmappedImageView, imageInitInfo.arrayLayers);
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
        if (imgCtx.allocation != VK_NULL_HANDLE) {
            core.getMemoryAllocator().destroyImage(imgCtx.image, imgCtx.allocation);
        } else {
            // created outside of the allocator (legacy BufferImageUtils::initImage path)
            vkDestroyImage(device, imgCtx.image, nullptr);
            vkFreeMemory(device, imgCtx.imageMemory, nullptr);
        }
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
