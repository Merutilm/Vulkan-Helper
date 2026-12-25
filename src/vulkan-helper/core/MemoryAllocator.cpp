//
// Created by Claude Opus 5.5 on 2026-12-22.
// Modified by Claude Opus 5.6 on 2026-12-26.
//

#include <vulkan-helper/core/MemoryAllocator.hpp>
#include <vulkan-helper/base/exception.hpp>
#include <vulkan-helper/base/logger.hpp>

namespace merutilm::vkh {

    MemoryAllocator::MemoryAllocator(Instance &instance, PhysicalDeviceLoader &physicalDevice,
                                     LogicalDevice &logicalDevice) :
        instance(instance), physicalDevice(physicalDevice), logicalDevice(logicalDevice) {
        MemoryAllocator::init();
    }

    MemoryAllocator::~MemoryAllocator() { MemoryAllocator::cleanup(); }

    void MemoryAllocator::init() {
        VmaAllocatorCreateFlags flags = 0;
        if (logicalDevice.isBufferDeviceAddressEnabled()) {
            flags |= VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
        }
        for (const char *ext: instance.getApplicationCreateInfo().deviceExtensions) {
            if (std::string_view(ext) == VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) {
                flags |= VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
            }
        }

        const VmaAllocatorCreateInfo createInfo = {
                .flags = flags,
                .physicalDevice = physicalDevice.getPhysicalDeviceHandle(),
                .device = logicalDevice.getLogicalDeviceHandle(),
                .preferredLargeHeapBlockSize = 0,
                .pAllocationCallbacks = nullptr,
                .pDeviceMemoryCallbacks = nullptr,
                .pHeapSizeLimit = nullptr,
                .pVulkanFunctions = nullptr,
                .instance = instance.getInstanceHandle(),
                .vulkanApiVersion = instance.getApplicationCreateInfo().version,
                .pTypeExternalMemoryHandleTypes = nullptr,
        };
        if (vmaCreateAllocator(&createInfo, &allocator) != VK_SUCCESS) {
            throw exception_init("Failed to create memory allocator!");
        }
    }

    void MemoryAllocator::cleanup() {
        if (allocator != VK_NULL_HANDLE) {
            vmaDestroyAllocator(allocator);
            allocator = VK_NULL_HANDLE;
        }
    }

    namespace {
        VmaAllocationCreateInfo toAllocationInfo(const VkMemoryPropertyFlags required) {
            VmaAllocationCreateInfo info = {};
            info.usage = VMA_MEMORY_USAGE_UNKNOWN;
            // HOST_CACHED is a preference in the legacy allocator (it falls back silently), keep that semantic.
            info.requiredFlags = required & ~VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
            info.preferredFlags = required & VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
            return info;
        }

        constexpr VkMemoryPropertyFlags FALLBACK_PROPERTIES =
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

        /** Calls create with the requested properties, and once more in host memory when the device is out of memory. */
        template<typename F>
            requires std::is_invocable_r_v<VkResult, F, const VmaAllocationCreateInfo &>
        VkResult allocateWithFallback(const VkMemoryPropertyFlags properties, F &&create) {
            const VkResult result = create(toAllocationInfo(properties));
            if (result != VK_ERROR_OUT_OF_DEVICE_MEMORY) {
                return result;
            }
            logger::log_err_silent("GPU Memory is fully used. using fallback allocation");
            return create(toAllocationInfo(FALLBACK_PROPERTIES));
        }
    } // namespace

    void MemoryAllocator::createBuffer(const VkBufferCreateInfo &createInfo, const VkMemoryPropertyFlags properties,
                                       VkBuffer *buffer, VmaAllocation *allocation,
                                       VkDeviceSize *allocationSize) const {
        VmaAllocationInfo resultInfo = {};
        const VkResult result = allocateWithFallback(properties, [&](const VmaAllocationCreateInfo &allocInfo) {
            return vmaCreateBuffer(allocator, &createInfo, &allocInfo, buffer, allocation, &resultInfo);
        });
        if (result != VK_SUCCESS) {
            throw exception_init(std::format("Failed to allocate buffer! ({})", static_cast<int>(result)));
        }
        *allocationSize = resultInfo.size;
    }

    void MemoryAllocator::createImage(const VkImageCreateInfo &createInfo, const VkMemoryPropertyFlags properties,
                                      VkImage *image, VmaAllocation *allocation, VkDeviceSize *allocationSize) const {
        VmaAllocationInfo resultInfo = {};
        const VkResult result = allocateWithFallback(properties, [&](const VmaAllocationCreateInfo &allocInfo) {
            return vmaCreateImage(allocator, &createInfo, &allocInfo, image, allocation, &resultInfo);
        });
        if (result != VK_SUCCESS) {
            throw exception_init(std::format("Failed to allocate image! ({})", static_cast<int>(result)));
        }
        *allocationSize = resultInfo.size;
    }

    void MemoryAllocator::unmapAll(const VmaAllocation allocation) const {
        // vkFreeMemory unmapped implicitly in the legacy allocator; VMA asserts instead. Keep the old contract.
        for (uint32_t guard = 0; guard < UINT8_MAX; ++guard) {
            VmaAllocationInfo info = {};
            vmaGetAllocationInfo(allocator, allocation, &info);
            if (info.pMappedData == nullptr) {
                return;
            }
            vmaUnmapMemory(allocator, allocation);
        }
    }

    void MemoryAllocator::destroyBuffer(const VkBuffer buffer, const VmaAllocation allocation) const {
        if (allocation != VK_NULL_HANDLE) {
            unmapAll(allocation);
        }
        vmaDestroyBuffer(allocator, buffer, allocation);
    }

    void MemoryAllocator::destroyImage(const VkImage image, const VmaAllocation allocation) const {
        if (allocation != VK_NULL_HANDLE) {
            unmapAll(allocation);
        }
        vmaDestroyImage(allocator, image, allocation);
    }

    std::byte *MemoryAllocator::map(const VmaAllocation allocation) const {
        void *data = nullptr;
        if (vmaMapMemory(allocator, allocation, &data) != VK_SUCCESS) {
            throw exception_invalid_state("Failed to map memory!");
        }
        return static_cast<std::byte *>(data);
    }

    void MemoryAllocator::unmap(const VmaAllocation allocation) const { vmaUnmapMemory(allocator, allocation); }

    void MemoryAllocator::flush(const VmaAllocation allocation, const VkDeviceSize offset,
                                const VkDeviceSize size) const {
        vmaFlushAllocation(allocator, allocation, offset, size);
    }

    void MemoryAllocator::invalidate(const VmaAllocation allocation, const VkDeviceSize offset,
                                     const VkDeviceSize size) const {
        vmaInvalidateAllocation(allocator, allocation, offset, size);
    }

    VkDeviceMemory MemoryAllocator::getDeviceMemory(const VmaAllocation allocation) const {
        VmaAllocationInfo info = {};
        vmaGetAllocationInfo(allocator, allocation, &info);
        return info.deviceMemory;
    }

    std::vector<MemoryHeapBudget> MemoryAllocator::queryBudget() const {
        const VkPhysicalDeviceMemoryProperties &props = physicalDevice.getPhysicalDeviceMemoryProperties();
        std::vector<VmaBudget> budgets(props.memoryHeapCount);
        vmaGetHeapBudgets(allocator, budgets.data());
        std::vector<MemoryHeapBudget> result(props.memoryHeapCount);
        for (uint32_t i = 0; i < props.memoryHeapCount; ++i) {
            result[i] = {.usage = budgets[i].usage,
                         .budget = budgets[i].budget,
                         .deviceLocal = (props.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0};
        }
        return result;
    }
} // namespace merutilm::vkh
