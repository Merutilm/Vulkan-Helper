//
// Created by Merutilm on 2025-08-04.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once
#include <vulkan-helper/engine/cmd/CommandPool.hpp>
#include <vulkan-helper/engine/cmd/CommandBuffer.hpp>
#include <vulkan-helper/engine/context/BufferContext.hpp>
#include <vulkan-helper/engine/context/ImageContext.hpp>
#include <vulkan-helper/engine/sync/Fence.hpp>

namespace merutilm::vkh {
    struct BufferImageContextUtils {
        static std::vector<VkImage> enumerateImages(const MultiframeImageContext &context);

        /**
        * Creates image from byte color array. result layout is <b>VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL.</b>
        */
        static ImageContext imageFromByteColorArray(Core & core, CommandPool & commandPool, VkFormat format,
                                                    uint32_t width, uint32_t height, uint32_t texChannels,
                                                    uint32_t channelBits, bool useMipmap,
                                                    const std::byte *data);

        /**
        * Creates image from file path. result layout is <b>VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL.</b>
        */
        static ImageContext imageFromPath(Core & core, CommandPool & commandPool, VkFormat format, bool useMipmap,
                                          std::string_view path);

        /**
         * Copies whole buffer.
         * @param commandBuffer The command buffer to record
         * @param srcBuffer The source buffer to copy.
         * @param dstBuffer The destination buffer to copy.
         * @param dstOffset The position to place the source buffer in the destination buffer, in bytes.
         */
        static void cmdCopyBuffer(const CommandBuffer &commandBuffer, const BufferContext &srcBuffer,
                                  const BufferContext &dstBuffer, VkDeviceSize dstOffset = 0);

        /**
         * Moves the buffer to the device-local memory. The host cannot access it until it is exposed.
         * @param commandPool The command pool to create a new command buffer
         * @param context The buffer to move. its localization must not be <b>ALWAYS_EXPOSED</b>, and its usage must contain <b>VK_BUFFER_USAGE_TRANSFER_SRC_BIT</b>
         * @param fence The fence to wait. If it is null, waits until the device is idle.
         */
        static void localize(CommandPool &commandPool, BufferContext &context,
                             const Fence *fence = nullptr);

        static void localize(CommandPool &commandPool, MultiframeBufferContext &context,
                             const Fence *fence = nullptr);

        /**
         * Moves the localized buffer to the host-visible memory, and maps it.
         * @param commandPool The command pool to create a new command buffer
         * @param context The buffer to move. its localization must be <b>BIDIRECTIONAL</b>, and its usage must contain <b>VK_BUFFER_USAGE_TRANSFER_SRC_BIT</b>
         * @param fence The fence to wait. If it is null, waits until the device is idle.
         */
        static void expose(CommandPool &commandPool, BufferContext &context, const Fence *fence = nullptr);

        static void expose(CommandPool &commandPool, MultiframeBufferContext &context,
                           const Fence *fence = nullptr);

        /**
         * Fills whole buffer with zero. The buffer can be used in the next commands without an additional barrier.
         * @param commandBuffer The command buffer to record
         * @param buffer The buffer to clear. its usage must contain <b>VK_BUFFER_USAGE_TRANSFER_DST_BIT</b>
         */
        static void cmdClearBuffer(VkCommandBuffer commandBuffer, const BufferContext &buffer);

        /**
         * Fills the first mip level of the image with the given color.
         * @param commandBuffer The command buffer to record
         * @param context The image to clear. its layout must be <b>VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL</b>
         * @param color The color to fill
         */
        static void cmdClearImage(VkCommandBuffer commandBuffer, const ImageContext &context,
                                  const VkClearColorValue &color);

        /**
         * Copies whole image to buffer.
         * @param commandBuffer The command buffer to record
         * @param context The source image to copy. its layout must be <b>VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL</b>
         * @param buffer The destination buffer to copy.
         */
        static void cmdCopyImageToBuffer(const CommandBuffer &commandBuffer, const ImageContext &context,
                                         const BufferContext &buffer);


        /**
         * Generates the Mipmap. Input layout of image Context must be <b>VK_IMAGE_LAYOUT_TRANSFER_SRC_BIT</b>.
         */
        static void cmdGenerateMipmaps(const CommandBuffer &commandBuffer, const ImageContext &context,
                                       VkImageLayout dstLayout);

        /**
        * Copy source image to destination image. srcContext layout must be <b>VK_IMAGE_LAYOUT_TRANSFER_SRC_BIT,</b> and dstContext layout must be <b>VK_IMAGE_LAYOUT_TRANSFER_DST_BIT.</b>
        */
        static void cmdCopyEqualSizeImage(VkCommandBuffer commandBuffer, uint32_t mipLevel,
                                          const ImageContext &srcContext, const ImageContext &dstContext);

        /**
        * Blit image to destination image. srcMipLevel layout must be <b>VK_IMAGE_LAYOUT_TRANSFER_SRC_BIT,</b> and dstMipLevel layout must be <b>VK_IMAGE_LAYOUT_TRANSFER_DST_BIT.</b>
        */
        static void cmdBlitImage(VkCommandBuffer commandBuffer, const ImageContext &imageContext, uint32_t srcMipLevel,
                                 uint32_t dstMipLevel);

    private:
        static void replaceBuffer(CommandPool &commandPool, BufferContext &context,
                                  VkMemoryPropertyFlags properties, VkAccessFlags srcAccessMask,
                                  VkPipelineStageFlags srcStageMask, const Fence *fence);
    };
}
