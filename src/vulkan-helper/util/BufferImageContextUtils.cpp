//
// Created by Merutilm on 2026-02-03.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#include <vulkan-helper/engine/executor/ScopedNewCommandBufferExecutor.hpp>
#include <vulkan-helper/util/BufferImageContextUtils.hpp>

#include <cstring>
#include <vulkan-helper/base/logger.hpp>
#include <vulkan-helper/util/BarrierUtils.hpp>

namespace merutilm::vkh {
    std::vector<VkImage> BufferImageContextUtils::enumerateImages(const MultiframeImageContext &context) {
        std::vector<VkImage> images(context.size());
        std::ranges::transform(context, images.begin(), [](const ImageContext &image) { return image.image; });
        return images;
    }

    ImageContext BufferImageContextUtils::imageFromByteColorArray(Core &core, CommandPool &commandPool,
                                                                  const VkFormat format, const uint32_t width,
                                                                  const uint32_t height, const uint32_t texChannels,
                                                                  const uint32_t channelBits, const bool useMipmap,
                                                                  const std::byte *const data) {
        const VkDeviceSize size = static_cast<uint64_t>(width) * static_cast<uint64_t>(height) *
                                  static_cast<uint64_t>(texChannels) * channelBits / 8;

        auto staging = BufferContext::createContext(
                core, {
                              .size = size,
                              .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                              .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                      });

        BufferContext::mapMemory(core, staging);
        memcpy(staging.mappedMemory, data, size);
        BufferContext::unmapMemory(core, staging);


        const ImageInitInfo initInfo = {
                .imageType = VK_IMAGE_TYPE_2D,
                .imageViewType = VK_IMAGE_VIEW_TYPE_2D,
                .imageFormat = format,
                .extent = {width, height, 1},
                .useMipmap = useMipmap,
                .arrayLayers = 1,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .imageTiling = VK_IMAGE_TILING_OPTIMAL,
                .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        };

        const ImageContext context = ImageContext::createContext(core, initInfo);

        // COMMAND START
        {
            const auto sce = ScopedNewCommandBufferExecutor(core, commandPool);
            const auto cbh = sce.getCommandBuffer().getCommandBufferHandle();
            const VkBufferImageCopy copyRegion = {.bufferOffset = 0,
                                                  .bufferRowLength = 0,
                                                  .bufferImageHeight = 0,
                                                  .imageSubresource = {.aspectMask = context.aspect,
                                                                       .mipLevel = 0,
                                                                       .baseArrayLayer = 0,
                                                                       .layerCount = 1

                                                  },
                                                  .imageOffset = {0, 0, 0},
                                                  .imageExtent = {width, height, 1}}; // copy original mip level


            vkCmdCopyBufferToImage(cbh, staging.buffer, context.image,
                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);

            if (useMipmap) {
                BarrierUtils::cmdImageMemoryBarrier(
                        cbh, context.image, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, context.aspect, 0, 1,
                        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
                cmdGenerateMipmaps(sce.getCommandBuffer(), context, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            } else {
                BarrierUtils::cmdImageMemoryBarrier(
                        cbh, context.image, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, context.aspect, 0, 1,
                        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
            }
        }
        // COMMAND END
        BufferContext::destroyContext(core, staging);
        return context;
    }

    ImageContext BufferImageContextUtils::imageArrayFromBytes(Core &core, CommandPool &commandPool, const VkFormat format,
                                                              const uint32_t width, const uint32_t height,
                                                              const uint32_t layers, const uint32_t texelBytes,
                                                              const std::byte *const data) {
        const VkDeviceSize size = static_cast<VkDeviceSize>(width) * height * layers * texelBytes;
        auto staging = BufferContext::createContext(
                core, {.size = size,
                       .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                       .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT});
        BufferContext::mapMemory(core, staging);
        memcpy(staging.mappedMemory, data, size);
        BufferContext::unmapMemory(core, staging);
        const ImageInitInfo initInfo = {
                .imageType = VK_IMAGE_TYPE_2D,
                .imageViewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY,
                .imageFormat = format,
                .extent = {width, height, 1},
                .useMipmap = true,
                .arrayLayers = layers,
                .samples = VK_SAMPLE_COUNT_1_BIT,
                .imageTiling = VK_IMAGE_TILING_OPTIMAL,
                .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        };
        const ImageContext context = ImageContext::createContext(core, initInfo);
        const uint32_t mipLevels = BufferImageUtils::getAvailableMipLevels(context.extent);
        {
            const auto sce = ScopedNewCommandBufferExecutor(core, commandPool);
            const VkCommandBuffer cbh = sce.getCommandBuffer().getCommandBufferHandle();
            const auto barrier = [&](const uint32_t mip, const uint32_t mipCount, const VkImageLayout from,
                                     const VkImageLayout to, const VkAccessFlags srcAccess, const VkAccessFlags dstAccess,
                                     const VkPipelineStageFlags srcStage, const VkPipelineStageFlags dstStage) {
                const VkImageMemoryBarrier b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                                                .pNext = nullptr,
                                                .srcAccessMask = srcAccess,
                                                .dstAccessMask = dstAccess,
                                                .oldLayout = from,
                                                .newLayout = to,
                                                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                                .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                                .image = context.image,
                                                .subresourceRange = {context.aspect, mip, mipCount, 0, layers}};
                vkCmdPipelineBarrier(cbh, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &b);
            };
            // all mips: undefined -> transfer dst
            barrier(0, mipLevels, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
                    VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            const VkBufferImageCopy region = {.bufferOffset = 0,
                                              .bufferRowLength = 0,
                                              .bufferImageHeight = 0,
                                              .imageSubresource = {context.aspect, 0, 0, layers},
                                              .imageOffset = {0, 0, 0},
                                              .imageExtent = {width, height, 1}};
            vkCmdCopyBufferToImage(cbh, staging.buffer, context.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
            for (uint32_t i = 1; i < mipLevels; ++i) {
                barrier(i - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_PIPELINE_STAGE_TRANSFER_BIT);
                const VkImageBlit blit = {
                        .srcSubresource = {context.aspect, i - 1, 0, layers},
                        .srcOffsets = {{0, 0, 0}, {std::max(1, static_cast<int32_t>(width >> (i - 1))),
                                                   std::max(1, static_cast<int32_t>(height >> (i - 1))), 1}},
                        .dstSubresource = {context.aspect, i, 0, layers},
                        .dstOffsets = {{0, 0, 0}, {std::max(1, static_cast<int32_t>(width >> i)),
                                                   std::max(1, static_cast<int32_t>(height >> i)), 1}}};
                vkCmdBlitImage(cbh, context.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, context.image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
                barrier(i - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
            }
            barrier(mipLevels - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        }
        BufferContext::destroyContext(core, staging);
        return context;
    }

    ImageContext BufferImageContextUtils::imageFromPath(Core &core, CommandPool &commandPool, const VkFormat format,
                                                        const bool useMipmap, const std::string_view path) {
        stbi_uc *data = nullptr;
        int width = 0;
        int height = 0;
        int texChannels = 0;
        data = stbi_load(path.data(), &width, &height, &texChannels, STBI_rgb_alpha);
        if (data == nullptr) {
            throw exception_init("Failed to load texture");
        }
        const ImageContext result = imageFromByteColorArray(core, commandPool, format, width, height, texChannels, 8,
                                                            useMipmap, reinterpret_cast<std::byte *>(data));
        stbi_image_free(data);
        return result;
    }

    void BufferImageContextUtils::cmdCopyBuffer(const CommandBuffer &commandBuffer, const BufferContext &srcBuffer,
                                                const BufferContext &dstBuffer, const VkDeviceSize dstOffset) {
        const VkBufferCopy copyRegion = {.srcOffset = 0, .dstOffset = dstOffset, .size = srcBuffer.bufferSize};
        vkCmdCopyBuffer(commandBuffer.getCommandBufferHandle(), srcBuffer.buffer, dstBuffer.buffer, 1, &copyRegion);
    }

    void BufferImageContextUtils::cmdFillBuffer(const VkCommandBuffer cbh, const BufferContext &buffer,
                                                const VkDeviceSize offset, const VkDeviceSize size,
                                                const uint32_t data) {
        if (offset % 4 != 0 || (size != VK_WHOLE_SIZE && size % 4 != 0)) {
            throw exception_invalid_args("fill offset and size must be multiples of 4");
        }
        vkCmdFillBuffer(cbh, buffer.buffer, offset, size, data);
    }

    std::vector<std::byte> BufferImageContextUtils::readbackBuffer(Core &core, CommandPool &commandPool,
                                                                   const BufferContext &src, const VkDeviceSize offset,
                                                                   const VkDeviceSize size) {
        if (offset > src.bufferSize) {
            throw exception_invalid_args("readback offset out of range");
        }
        const VkDeviceSize copySize = size == VK_WHOLE_SIZE ? src.bufferSize - offset : size;
        if (offset + copySize > src.bufferSize) {
            throw exception_invalid_args("readback range out of buffer");
        }
        if (copySize == 0) {
            return {};
        }

        BufferContext staging = BufferContext::createContext(
                core, {.size = copySize,
                       .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                       .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT});
        {
            const ScopedNewCommandBufferExecutor executor(core, commandPool);
            const VkCommandBuffer cbh = executor.getCommandBuffer().getCommandBufferHandle();
            const VkMemoryBarrier before = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
                                            .pNext = nullptr,
                                            .srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT,
                                            .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT};
            vkCmdPipelineBarrier(cbh, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &before,
                                 0, nullptr, 0, nullptr);
            const VkBufferCopy region = {.srcOffset = offset, .dstOffset = 0, .size = copySize};
            vkCmdCopyBuffer(cbh, src.buffer, staging.buffer, 1, &region);
            const VkMemoryBarrier after = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
                                           .pNext = nullptr,
                                           .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
                                           .dstAccessMask = VK_ACCESS_HOST_READ_BIT};
            vkCmdPipelineBarrier(cbh, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &after, 0,
                                 nullptr, 0, nullptr);
        } // submits and waits

        BufferContext::mapMemory(core, staging);
        BufferContext::invalidate(core, staging); // required when the chosen memory is not HOST_COHERENT
        std::vector<std::byte> result(copySize);
        memcpy(result.data(), staging.mappedMemory, copySize);
        BufferContext::unmapMemory(core, staging);
        BufferContext::destroyContext(core, staging);
        return result;
    }

    void BufferImageContextUtils::localize(CommandPool &commandPool, BufferContext &context,
                                           const Fence *const fence) {
        if (context.localized) {
            logger::log_err_silent("Double-call of BufferImageContextUtils::localize()");
            return;
        }
        if (context.localization == BufferLocalization::ALWAYS_EXPOSED) {
            logger::log_err_silent("Localize is not allowed : BufferLocalization is ALWAYS_EXPOSED");
            return;
        }

        replaceBuffer(commandPool, context, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_ACCESS_HOST_WRITE_BIT,
                      VK_PIPELINE_STAGE_HOST_BIT, fence);
    }

    void BufferImageContextUtils::localize(CommandPool &commandPool, MultiframeBufferContext &context,
                                           const Fence *const fence) {
        for (auto &ctx: context) {
            localize(commandPool, ctx, fence);
        }
    }

    void BufferImageContextUtils::expose(CommandPool &commandPool, BufferContext &context,
                                         const Fence *const fence) {
        if (!context.localized) {
            logger::log_err_silent("Double-call of BufferImageContextUtils::expose()");
            return;
        }
        if (context.localization != BufferLocalization::BIDIRECTIONAL) {
            logger::log_err_silent("Expose is not allowed : BufferLocalization is not BIDIRECTIONAL");
            return;
        }

        replaceBuffer(commandPool, context,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                      VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, fence);
        BufferContext::mapMemory(commandPool.core, context);
    }

    void BufferImageContextUtils::expose(CommandPool &commandPool, MultiframeBufferContext &context,
                                         const Fence *const fence) {
        for (auto &ctx: context) {
            expose(commandPool, ctx, fence);
        }
    }

    void BufferImageContextUtils::replaceBuffer(CommandPool &commandPool, BufferContext &context,
                                                const VkMemoryPropertyFlags properties,
                                                const VkAccessFlags srcAccessMask,
                                                const VkPipelineStageFlags srcStageMask, const Fence *const fence) {
        Core &core = commandPool.core;
        const BufferContext newContext =
                BufferContext::createContext(core, {.size = context.bufferSize,
                                                    .usage = context.usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                                    .properties = properties,
                                                    .localization = context.localization,
                                                    // stays exportable; the new memory must be exported again
                                                    .exportHandleTypes = context.exportHandleTypes});
        // NEW COMMAND BUFFER
        {
            const auto cex = ScopedNewCommandBufferExecutor(core, commandPool);
            const VkCommandBuffer cbh = cex.getCommandBuffer().getCommandBufferHandle();
            BarrierUtils::cmdBufferMemoryBarrier(cbh, srcAccessMask, VK_ACCESS_TRANSFER_READ_BIT, context.buffer, 0,
                                                 context.bufferSize, srcStageMask, VK_PIPELINE_STAGE_TRANSFER_BIT);
            cmdCopyBuffer(cex.getCommandBuffer(), context, newContext);
            BarrierUtils::cmdBufferMemoryBarrier(cbh, VK_ACCESS_TRANSFER_WRITE_BIT,
                                                 VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                                                 newContext.buffer, 0, newContext.bufferSize,
                                                 VK_PIPELINE_STAGE_TRANSFER_BIT,
                                                 VK_PIPELINE_STAGE_ALL_COMMANDS_BIT | VK_PIPELINE_STAGE_HOST_BIT);
        }

        if (fence == nullptr) {
            core.getLogicalDevice().waitDeviceIdle();
        } else {
            fence->wait();
        }

        if (context.mappedMemory != nullptr)
            BufferContext::unmapMemory(core, context);
        BufferContext::destroyContext(core, context);
        context = newContext;
    }

    void BufferImageContextUtils::cmdClearBuffer(const VkCommandBuffer commandBuffer, const BufferContext &buffer) {
        vkCmdFillBuffer(commandBuffer, buffer.buffer, 0, VK_WHOLE_SIZE, 0);
        BarrierUtils::cmdBufferMemoryBarrier(commandBuffer, VK_ACCESS_TRANSFER_WRITE_BIT,
                                             VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, buffer.buffer, 0,
                                             VK_WHOLE_SIZE, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                             VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
    }

    void BufferImageContextUtils::cmdClearImage(const VkCommandBuffer commandBuffer, const ImageContext &context,
                                                const VkClearColorValue &color) {
        const VkImageSubresourceRange range = {.aspectMask = context.aspect,
                                               .baseMipLevel = 0,
                                               .levelCount = 1,
                                               .baseArrayLayer = 0,
                                               .layerCount = 1};
        vkCmdClearColorImage(commandBuffer, context.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &color, 1, &range);
    }

    void BufferImageContextUtils::cmdCopyImageToBuffer(const CommandBuffer &commandBuffer, const ImageContext &context,
                                                       const BufferContext &buffer) {
        const VkBufferImageCopy copyRegion = {.bufferOffset = 0,
                                              .bufferRowLength = 0,
                                              .bufferImageHeight = 0,
                                              .imageSubresource = {.aspectMask = context.aspect,
                                                                   .mipLevel = 0,
                                                                   .baseArrayLayer = 0,
                                                                   .layerCount = 1},
                                              .imageOffset = {0, 0, 0},
                                              .imageExtent = {context.extent.width, context.extent.height, 1}};
        vkCmdCopyImageToBuffer(commandBuffer.getCommandBufferHandle(), context.image,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer.buffer, 1, &copyRegion);
    }

    void BufferImageContextUtils::cmdGenerateMipmaps(const CommandBuffer &commandBuffer,
                                                     const ImageContext &context, const VkImageLayout dstLayout) {
        uint32_t mipWidth = context.extent.width;
        uint32_t mipHeight = context.extent.height;
        const auto mipLevels = BufferImageUtils::getAvailableMipLevels(context.extent);

        for (uint32_t i = 1; i < mipLevels; ++i) {
            BarrierUtils::cmdImageMemoryBarrier(commandBuffer.getCommandBufferHandle(), context.image, 0,
                                                VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, context.aspect, i, 1,
                                                VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

            cmdBlitImage(commandBuffer.getCommandBufferHandle(), context, i - 1, i);

            BarrierUtils::cmdImageMemoryBarrier(commandBuffer.getCommandBufferHandle(), context.image,
                                                VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                                                VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstLayout, context.aspect, i - 1, 1,
                                                VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

            if (i < mipLevels - 1) {
                BarrierUtils::cmdImageMemoryBarrier(commandBuffer.getCommandBufferHandle(), context.image,
                                                    VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                                                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                                    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, context.aspect, i, 1,
                                                    VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            }

            mipWidth = std::max(mipWidth / 2, static_cast<uint32_t>(1));
            mipHeight = std::max(mipHeight / 2, static_cast<uint32_t>(1));
        }
        BarrierUtils::cmdImageMemoryBarrier(commandBuffer.getCommandBufferHandle(), context.image,
                                            VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, dstLayout, context.aspect, mipLevels - 1, 1,
                                            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    }

    void BufferImageContextUtils::cmdCopyEqualSizeImage(const VkCommandBuffer commandBuffer, const uint32_t mipLevel,
                                                        const ImageContext &srcContext,
                                                        const ImageContext &dstContext) {
        const VkImageCopy copyRegion = {
                .srcSubresource = {.aspectMask = srcContext.aspect,
                                   .mipLevel = mipLevel,
                                   .baseArrayLayer = 0,
                                   .layerCount = 1},
                .srcOffset = {0, 0, 0},
                .dstSubresource = {.aspectMask = dstContext.aspect,
                                   .mipLevel = mipLevel,
                                   .baseArrayLayer = 0,
                                   .layerCount = 1},
                .dstOffset = {0, 0, 0},
                .extent = {.width = srcContext.extent.width, .height = srcContext.extent.height, .depth = 1},
        };
        vkCmdCopyImage(commandBuffer, srcContext.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dstContext.image,
                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
    }

    void BufferImageContextUtils::cmdBlitImage(const VkCommandBuffer commandBuffer, const ImageContext &imageContext,
                                               const uint32_t srcMipLevel, const uint32_t dstMipLevel) {
        const int32_t srcWidth = static_cast<int32_t>(imageContext.extent.width) >> srcMipLevel;
        const int32_t srcHeight = static_cast<int32_t>(imageContext.extent.height) >> srcMipLevel;

        const int32_t dstWidth = static_cast<int32_t>(imageContext.extent.width) >> dstMipLevel;
        const int32_t dstHeight = static_cast<int32_t>(imageContext.extent.height) >> dstMipLevel;

        const VkImageBlit blit = {.srcSubresource = {.aspectMask = imageContext.aspect,
                                                     .mipLevel = srcMipLevel,
                                                     .baseArrayLayer = 0,
                                                     .layerCount = 1},
                                  .srcOffsets = {VkOffset3D{0, 0, 0}, VkOffset3D{srcWidth, srcHeight, 1}},
                                  .dstSubresource = {.aspectMask = imageContext.aspect,
                                                     .mipLevel = dstMipLevel,
                                                     .baseArrayLayer = 0,
                                                     .layerCount = 1},
                                  .dstOffsets = {VkOffset3D{0, 0, 0}, VkOffset3D{dstWidth, dstHeight, 1}}};


        vkCmdBlitImage(commandBuffer, imageContext.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, imageContext.image,
                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
    }
} // namespace merutilm::vkh
