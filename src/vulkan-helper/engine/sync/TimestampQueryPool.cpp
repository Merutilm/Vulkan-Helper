//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#include <vulkan-helper/engine/sync/TimestampQueryPool.hpp>
#include <vulkan-helper/base/vkh_base.hpp>
#include <vulkan-helper/util/Constants.hpp>

namespace merutilm::vkh {

    TimestampQueryPool::TimestampQueryPool(Core &core, const uint32_t capacity) : CoreHandler(core), capacity(capacity) {
        TimestampQueryPool::init();
    }

    TimestampQueryPool::~TimestampQueryPool() { TimestampQueryPool::cleanup(); }

    void TimestampQueryPool::init() {
        if (capacity == 0) {
            throw exception_invalid_args("timestamp query capacity must be positive");
        }
        const VkPhysicalDevice pd = core.getPhysicalDeviceLoader().getPhysicalDeviceHandle();
        timestampPeriodNs = core.getPhysicalDeviceLoader().getPhysicalDeviceProperties().limits.timestampPeriod;

        uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(pd, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(pd, &familyCount, families.data());
        const uint32_t family = core.getPhysicalDeviceLoader().getQueueFamilyIndices().graphicsAndComputeFamily.value();
        const uint32_t validBits = families[family].timestampValidBits;
        validMask = validBits == 0 ? 0 : validBits >= 64 ? ~0ull : (1ull << validBits) - 1;

        const VkQueryPoolCreateInfo createInfo = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                                  .pNext = nullptr,
                                                  .flags = 0,
                                                  .queryType = VK_QUERY_TYPE_TIMESTAMP,
                                                  .queryCount = capacity,
                                                  .pipelineStatistics = 0};
        pools.resize(Constants::MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
        writtenCount.resize(Constants::MAX_FRAMES_IN_FLIGHT, 0);
        for (auto &pool: pools) {
            if (vkCreateQueryPool(core.getLogicalDevice().getLogicalDeviceHandle(), &createInfo, nullptr, &pool) !=
                VK_SUCCESS) {
                throw exception_init("Failed to create timestamp query pool!");
            }
        }
    }

    void TimestampQueryPool::cleanup() {
        for (const auto pool: pools) {
            vkDestroyQueryPool(core.getLogicalDevice().getLogicalDeviceHandle(), pool, nullptr);
        }
        pools.clear();
    }

    void TimestampQueryPool::cmdReset(const VkCommandBuffer cbh, const uint32_t frameIndex) {
        vkCmdResetQueryPool(cbh, pools[frameIndex], 0, capacity);
        writtenCount[frameIndex] = 0;
    }

    void TimestampQueryPool::cmdWrite(const VkCommandBuffer cbh, const uint32_t frameIndex, const uint32_t slot,
                                      const VkPipelineStageFlagBits stage) {
        safe_array::check_index(slot, capacity, "timestamp slot");
        vkCmdWriteTimestamp(cbh, stage, pools[frameIndex], slot);
        writtenCount[frameIndex] = std::max(writtenCount[frameIndex], slot + 1);
    }

    std::optional<std::vector<double>> TimestampQueryPool::fetchMilliseconds(const uint32_t frameIndex) const {
        const uint32_t count = writtenCount[frameIndex];
        if (count == 0 || !isSupported()) {
            return std::nullopt;
        }
        // value + availability pairs
        std::vector<uint64_t> raw(static_cast<size_t>(count) * 2);
        const VkResult result = vkGetQueryPoolResults(
                core.getLogicalDevice().getLogicalDeviceHandle(), pools[frameIndex], 0, count,
                raw.size() * sizeof(uint64_t), raw.data(), sizeof(uint64_t) * 2,
                VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        if (result != VK_SUCCESS && result != VK_NOT_READY) {
            throw exception_invalid_state("Failed to fetch timestamp query results!");
        }
        std::vector<double> ms(count);
        const uint64_t base = raw[0] & validMask;
        for (uint32_t i = 0; i < count; ++i) {
            if (raw[i * 2 + 1] == 0) {
                return std::nullopt;
            }
            const uint64_t ticks = ((raw[i * 2] & validMask) - base) & validMask; // wrap-safe within valid bits
            ms[i] = static_cast<double>(ticks) * timestampPeriodNs * 1e-6;
        }
        return ms;
    }
} // namespace merutilm::vkh
