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
        BufferImageUtils::initBuffer(core, bufferInitInfo, &result.buffer, &result.bufferMemory, &result.allocationSize);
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
        vkMapMemory(core.getLogicalDevice().getLogicalDeviceHandle(), context.bufferMemory, 0, context.allocationSize,
                    0, reinterpret_cast<void **>(&context.mappedMemory));
    }

    void BufferContext::unmapMemory(Core & core, const MultiframeBufferContext &context) {
        for (auto &ctx: context) {
            unmapMemory(core, ctx);
        }
    }

    void BufferContext::unmapMemory(Core & core, const BufferContext &context) {
        vkUnmapMemory(core.getLogicalDevice().getLogicalDeviceHandle(), context.bufferMemory);
    }


    void BufferContext::flush(const VkDevice device, const BufferContext &bufCtx) {
        const VkMappedMemoryRange mappedMemoryRange = {
            .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
            .pNext = nullptr,
            .memory = bufCtx.bufferMemory,
            .offset = 0,
            .size = bufCtx.allocationSize

        };
        vkFlushMappedMemoryRanges(device, 1, &mappedMemoryRange);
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
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        vkDestroyBuffer(device, bufCtx.buffer, nullptr);
        vkFreeMemory(device, bufCtx.bufferMemory, nullptr);
    }
}
