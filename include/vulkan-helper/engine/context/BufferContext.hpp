//
// Created by Merutilm on 2025-09-05.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once
#include <vulkan-helper/base/pch.hpp>
#include <vulkan-helper/core/Core.hpp>
#include <vulkan-helper/engine/wrapped/BufferInitInfo.hpp>

namespace merutilm::vkh {
    struct BufferContext;

    using MultiframeBufferContext = std::vector<BufferContext>;

    struct BufferContext {
        VkBuffer buffer = VK_NULL_HANDLE;
        /**
         * The VkDeviceMemory block the buffer lives in. Since VMA sub-allocates, it is SHARED with other
         * resources: never map or free it directly, use mapMemory / destroyContext.
         * Exception: an exportable buffer (exportHandleTypes != 0) owns a dedicated block, which is the memory to
         * export (vkGetMemoryFdKHR / vkGetMemoryWin32HandleKHR).
         */
        VkDeviceMemory bufferMemory = VK_NULL_HANDLE;
        /** VK_NULL_HANDLE for exportable buffers: they are allocated outside VMA (dedicated, export info chained). */
        VmaAllocation allocation = VK_NULL_HANDLE;
        /** The external memory handle types the memory can be exported as (0: not exportable, VMA allocated). */
        VkExternalMemoryHandleTypeFlags exportHandleTypes = 0;
        VkDeviceSize bufferSize = 0;
        VkDeviceSize allocationSize = 0;
        std::byte *mappedMemory = nullptr;
        VkBufferUsageFlags usage = 0;
        /** The allowed directions to move the buffer. */
        BufferLocalization localization = BufferLocalization::ALWAYS_EXPOSED;
        /** true if the buffer is in the device-local memory, the host cannot access it. */
        bool localized = false;

        static BufferContext createContext(Core & core, const BufferInitInfo &bufferInitInfo);

        static MultiframeBufferContext createMultiframeContext(Core &core,
                                                               const BufferInitInfo &bufferInitInfo);

        static void mapMemory(Core & core, MultiframeBufferContext &context);


        static void mapMemory(Core & core, BufferContext &context);

        static void unmapMemory(Core & core, const MultiframeBufferContext &context);

        static void unmapMemory(Core & core, const BufferContext &context);

        template<typename T>
        static void fill(const BufferContext &bufCtx, const std::vector<T> &vec);

        [[deprecated("use flush(Core &, const BufferContext &)")]]
        static void flush(VkDevice device, const BufferContext &bufCtx);

        static void flush(Core &core, const BufferContext &bufCtx);

        static void invalidate(Core &core, const BufferContext &bufCtx);

        /**
         * Requires VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT and Vulkan12Features::bufferDeviceAddress.
         */
        [[nodiscard]] static VkDeviceAddress getDeviceAddress(Core &core, const BufferContext &bufCtx);

        static void fillZero(const BufferContext &bufCtx);

        template<typename T>
        static void set(const BufferContext &context, uint32_t index, const T &value);


        template<typename T>
        static T get(const BufferContext &context, uint32_t index);

        static std::vector<std::byte> getRaw(const BufferContext &context, uint32_t offset, uint32_t size);

        static void destroyContext(Core & core, const MultiframeBufferContext &bufCtx);


        static void destroyContext(Core & core, const BufferContext &bufCtx);
    };

    template<typename T>
    void BufferContext::fill(const BufferContext &bufCtx, const std::vector<T> &vec) {
        const size_t size = vec.size() * sizeof(T);
        if (size != bufCtx.bufferSize) {
            throw exception_invalid_args(std::format("Buffer size mismatch : {} and {}", size, bufCtx.bufferSize));
        }
        memcpy(bufCtx.mappedMemory, vec.data(), size);
    }
    template<typename T>
    void BufferContext::set(const BufferContext &context, const uint32_t index, const T &value) {
        memcpy(context.mappedMemory + index * sizeof(T), &value, sizeof(T));
    }

    template<typename T>
    T BufferContext::get(const BufferContext &context, const uint32_t index) {
        T value;
        memcpy(&value, context.mappedMemory + index * sizeof(T), sizeof(T));
        return value;
    }

}
