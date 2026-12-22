//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include <vk_mem_alloc.h>
#include <vulkan-helper/handle/Handler.hpp>
#include "Instance.hpp"
#include "LogicalDevice.hpp"
#include "PhysicalDeviceLoader.hpp"

namespace merutilm::vkh {

    struct MemoryHeapBudget {
        VkDeviceSize usage;
        VkDeviceSize budget;
        bool deviceLocal;
    };

    /**
     * Owns the VmaAllocator of a Core. Every BufferContext / ImageContext created through the engine is sub-allocated
     * here, so vkAllocateMemory is called per memory block, not per resource.
     */
    class MemoryAllocator final : public Handler {
        Instance &instance;
        PhysicalDeviceLoader &physicalDevice;
        LogicalDevice &logicalDevice;
        VmaAllocator allocator = VK_NULL_HANDLE;

    public:
        explicit MemoryAllocator(Instance &instance, PhysicalDeviceLoader &physicalDevice, LogicalDevice &logicalDevice);

        ~MemoryAllocator() override;

        MemoryAllocator(const MemoryAllocator &) = delete;

        MemoryAllocator &operator=(const MemoryAllocator &) = delete;

        MemoryAllocator(MemoryAllocator &&) = delete;

        MemoryAllocator &operator=(MemoryAllocator &&) = delete;

        [[nodiscard]] VmaAllocator getAllocatorHandle() const { return allocator; }

        /**
         * @param properties required memory property flags. When a DEVICE_LOCAL request runs out of memory, the
         * allocation falls back to HOST_VISIBLE | HOST_COHERENT (same policy as the legacy allocator).
         */
        void createBuffer(const VkBufferCreateInfo &createInfo, VkMemoryPropertyFlags properties, VkBuffer *buffer,
                          VmaAllocation *allocation, VkDeviceSize *allocationSize) const;

        void createImage(const VkImageCreateInfo &createInfo, VkMemoryPropertyFlags properties, VkImage *image,
                         VmaAllocation *allocation, VkDeviceSize *allocationSize) const;

        void destroyBuffer(VkBuffer buffer, VmaAllocation allocation) const;

        void destroyImage(VkImage image, VmaAllocation allocation) const;

        [[nodiscard]] std::byte *map(VmaAllocation allocation) const;

        void unmap(VmaAllocation allocation) const;

        void flush(VmaAllocation allocation, VkDeviceSize offset, VkDeviceSize size) const;

        void invalidate(VmaAllocation allocation, VkDeviceSize offset, VkDeviceSize size) const;

        [[nodiscard]] VkDeviceMemory getDeviceMemory(VmaAllocation allocation) const;

        /**
         * Per-heap usage and budget. Accurate only when VK_EXT_memory_budget is in the device extensions;
         * otherwise VMA estimates the budget as 80% of the heap size.
         */
        [[nodiscard]] std::vector<MemoryHeapBudget> queryBudget() const;

    protected:
        void init() override;

        void cleanup() override;

    private:
        void unmapAll(VmaAllocation allocation) const;
    };
} // namespace merutilm::vkh
