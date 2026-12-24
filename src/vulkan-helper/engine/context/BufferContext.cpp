//
// Created by Merutilm on 2026-02-03.
// Modified by Claude Opus 5.6 on 2026-12-23.
//
#include <vulkan-helper/engine/context/BufferContext.hpp>

#include <cstring>
#include <vulkan-helper/util/BufferImageUtils.hpp>
#include "vulkan-helper/util/Constants.hpp"

namespace merutilm::vkh {
    BufferContext BufferContext::createContext(Core & core, const BufferInitInfo &bufferInitInfo) {
        BufferContext result = {};
        const VkBufferCreateInfo createInfo = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                                               .pNext = nullptr,
                                               .flags = 0,
                                               .size = bufferInitInfo.size,
                                               .usage = bufferInitInfo.usage,
                                               .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                                               .queueFamilyIndexCount = 0,
                                               .pQueueFamilyIndices = nullptr};
        if (bufferInitInfo.exportHandleTypes != 0) {
            // exportable memory must be a dedicated allocation with the export info chained: allocated directly
            // (BufferImageUtils::initBuffer), not by VMA. allocation stays VK_NULL_HANDLE and marks this path.
            BufferImageUtils::initBuffer(core, bufferInitInfo, &result.buffer, &result.bufferMemory,
                                         &result.allocationSize);
        } else {
            const MemoryAllocator &allocator = core.getMemoryAllocator();
            allocator.createBuffer(createInfo, bufferInitInfo.properties, &result.buffer, &result.allocation,
                                   &result.allocationSize);
            result.bufferMemory = allocator.getDeviceMemory(result.allocation);
        }
        result.exportHandleTypes = bufferInitInfo.exportHandleTypes;
        result.bufferSize = bufferInitInfo.size;
        result.usage = bufferInitInfo.usage;
        result.localization = bufferInitInfo.localization;
        result.localized = (bufferInitInfo.properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) == 0;
        return result;
    }

    MultiframeBufferContext BufferContext::createMultiframeContext(Core & core, const BufferInitInfo &bufferInitInfo) {
        std::vector<BufferContext> result(Constants::MAX_FRAMES_IN_FLIGHT);

        for (uint32_t i = 0; i < Constants::MAX_FRAMES_IN_FLIGHT; ++i) {
            result[i] = createContext(core, bufferInitInfo);
        }

        return result;
    }

    void BufferContext::mapMemory(Core & core, MultiframeBufferContext &context) {
        for (auto &ctx: context) {
            mapMemory(core, ctx);
        }
    }

    void BufferContext::mapMemory(Core & core, BufferContext &context) {
        if (context.allocation == VK_NULL_HANDLE) {
            vkMapMemory(core.getLogicalDevice().getLogicalDeviceHandle(), context.bufferMemory, 0, VK_WHOLE_SIZE, 0,
                        reinterpret_cast<void **>(&context.mappedMemory));
            return;
        }
        context.mappedMemory = core.getMemoryAllocator().map(context.allocation);
    }

    void BufferContext::unmapMemory(Core & core, const MultiframeBufferContext &context) {
        for (auto &ctx: context) {
            unmapMemory(core, ctx);
        }
    }

    void BufferContext::unmapMemory(Core & core, const BufferContext &context) {
        if (context.allocation == VK_NULL_HANDLE) {
            vkUnmapMemory(core.getLogicalDevice().getLogicalDeviceHandle(), context.bufferMemory);
            return;
        }
        core.getMemoryAllocator().unmap(context.allocation);
    }


    void BufferContext::flush(const VkDevice device, const BufferContext &bufCtx) {
        const VkMappedMemoryRange mappedMemoryRange = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .pNext = nullptr,
            .memory = bufCtx.bufferMemory,
            // the block is shared (sub-allocated), so flush it whole: correct, only slower than flush(Core &, ...)
            .offset = 0,
            .size = VK_WHOLE_SIZE

        };
        vkFlushMappedMemoryRanges(device, 1, &mappedMemoryRange);
    }

    namespace {
        /** Whole dedicated block (the exportable path owns it alone). */
        VkMappedMemoryRange wholeRange(const BufferContext &bufCtx) {
            return {.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
                    .pNext = nullptr,
                    .memory = bufCtx.bufferMemory,
                    .offset = 0,
                    .size = VK_WHOLE_SIZE};
        }
    } // namespace

    void BufferContext::flush(Core &core, const BufferContext &bufCtx) {
        if (bufCtx.allocation == VK_NULL_HANDLE) {
            const VkMappedMemoryRange range = wholeRange(bufCtx);
            vkFlushMappedMemoryRanges(core.getLogicalDevice().getLogicalDeviceHandle(), 1, &range);
            return;
        }
        core.getMemoryAllocator().flush(bufCtx.allocation, 0, VK_WHOLE_SIZE);
    }

    void BufferContext::invalidate(Core &core, const BufferContext &bufCtx) {
        if (bufCtx.allocation == VK_NULL_HANDLE) {
            const VkMappedMemoryRange range = wholeRange(bufCtx);
            vkInvalidateMappedMemoryRanges(core.getLogicalDevice().getLogicalDeviceHandle(), 1, &range);
            return;
        }
        core.getMemoryAllocator().invalidate(bufCtx.allocation, 0, VK_WHOLE_SIZE);
    }

    VkDeviceAddress BufferContext::getDeviceAddress(Core &core, const BufferContext &bufCtx) {
        const VkBufferDeviceAddressInfo info = {
                .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO, .pNext = nullptr, .buffer = bufCtx.buffer};
        return vkGetBufferDeviceAddress(core.getLogicalDevice().getLogicalDeviceHandle(), &info);
    }

    void BufferContext::fillZero(const BufferContext &bufCtx) {
        std::fill_n(bufCtx.mappedMemory, bufCtx.bufferSize, static_cast<std::byte>(0));
    }


    std::vector<std::byte> BufferContext::getRaw(const BufferContext &context, const uint32_t offset,
        const uint32_t size) {
        std::vector<std::byte> value(size);
        memcpy(value.data(), context.mappedMemory + offset, size);
        return value;
    }

    void BufferContext::destroyContext(Core & core, const MultiframeBufferContext &bufCtx) {
        for (const auto &ctx: bufCtx) {
            destroyContext(core, ctx);
        }
    }

    void BufferContext::destroyContext(Core & core, const BufferContext &bufCtx) {
        if (bufCtx.buffer == VK_NULL_HANDLE) {
            return;
        }
        if (bufCtx.allocation == VK_NULL_HANDLE) {
            // exportable (dedicated) path: freeing the memory also unmaps it
            const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
            vkDestroyBuffer(device, bufCtx.buffer, nullptr);
            vkFreeMemory(device, bufCtx.bufferMemory, nullptr);
            return;
        }
        // an allocation mapped through mapMemory is unmapped by VMA on destruction
        core.getMemoryAllocator().destroyBuffer(bufCtx.buffer, bufCtx.allocation);
    }
}
