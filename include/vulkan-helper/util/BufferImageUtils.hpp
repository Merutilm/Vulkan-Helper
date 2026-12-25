//
// Created by Merutilm on 2025-07-10.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once
#include <vulkan-helper/base/vkh_base.hpp>
#include <vulkan-helper/core/Core.hpp>
#include <vulkan-helper/engine/wrapped/BufferInitInfo.hpp>
#include <vulkan-helper/engine/wrapped/ImageInitInfo.hpp>

namespace merutilm::vkh {
    struct BufferImageUtils {
        BufferImageUtils() = delete;


        /** Create info of an image, the mip levels are derived from useMipmap. */
        [[nodiscard]] static VkImageCreateInfo genImageCreateInfo(const ImageInitInfo &iii);

        static void allocateMemory(VkDevice device, const VkPhysicalDeviceMemoryProperties &memProperties,
                            const VkMemoryRequirements &memRequirements, VkMemoryPropertyFlags properties,
                            VkDeviceMemory *memory, const void *pNext = nullptr);

        /** View of the first mipLevels levels and layerCount layers. */
        static void createImageView(VkDevice device, VkImage image, VkImageViewType imageViewType, VkFormat imageFormat,
                                    VkImageView *writeImageView, uint32_t layerCount = 1, uint32_t mipLevels = 1);

        static VkImageAspectFlags getAspectMask(VkFormat format);

        static void initBuffer(Core &core, const BufferInitInfo &bii, VkBuffer *buffer, VkDeviceMemory *bufferMemory,
                               VkDeviceSize *allocationSize);

        static void initBuffer(VkDevice device, const VkPhysicalDeviceMemoryProperties &memProperties,
                               const BufferInitInfo &bii, VkBuffer *buffer, VkDeviceMemory *bufferMemory,
                               VkDeviceSize *allocationSize);

        [[nodiscard]] static VkBufferCreateInfo genBufferCreateInfo(VkDeviceSize size, VkBufferUsageFlags usage,
                                                                    const void *pNext = nullptr);

        static void createBuffer(VkDevice device, VkDeviceSize size, VkBufferUsageFlags usage,
                                 VkBuffer *buffer, VkExternalMemoryHandleTypeFlags exportHandleTypes = 0);


        static void allocateBufferMemory(VkDevice device, const VkPhysicalDeviceMemoryProperties &memProperties,
                                         VkMemoryPropertyFlags properties, VkBuffer buffer,
                                         VkDeviceMemory *bufferMemory, VkDeviceSize *allocationSize,
                                         VkExternalMemoryHandleTypeFlags exportHandleTypes = 0);


        static uint32_t findMemoryTypeIndex(const VkPhysicalDeviceMemoryProperties &memProperties,
                                            uint32_t memoryTypeBits, VkMemoryPropertyFlags properties);

        static uint32_t genMipLevels(const ImageInitInfo &iii);

        static uint32_t getAvailableMipLevels(const VkExtent2D &extent);
    };
}
