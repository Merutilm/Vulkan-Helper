//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include <vulkan-helper/handle/CoreHandler.hpp>

namespace merutilm::vkh {

    /**
     * GPU timestamps, one query pool per frame in flight.
     *
     * Per frame:
     *   cmdReset(cbh, frameIndex)                 -- outside a render pass, before the first cmdWrite
     *   cmdWrite(cbh, frameIndex, slot, stage)    -- any number of slots < capacity
     *   ... submit, and once that frame's fence has signalled (e.g. the next time the same frameIndex comes around):
     *   fetchMilliseconds(frameIndex)             -- elapsed time of every slot relative to slot 0
     */
    class TimestampQueryPool final : public CoreHandler {
        uint32_t capacity;
        std::vector<VkQueryPool> pools = {};
        std::vector<uint32_t> writtenCount = {};
        double timestampPeriodNs = 1;
        uint64_t validMask = ~0ull;

    public:
        explicit TimestampQueryPool(Core &core, uint32_t capacity);

        ~TimestampQueryPool() override;

        TimestampQueryPool(const TimestampQueryPool &) = delete;

        TimestampQueryPool &operator=(const TimestampQueryPool &) = delete;

        TimestampQueryPool(TimestampQueryPool &&) = delete;

        TimestampQueryPool &operator=(TimestampQueryPool &&) = delete;

        [[nodiscard]] bool isSupported() const { return validMask != 0; }

        [[nodiscard]] uint32_t getCapacity() const { return capacity; }

        void cmdReset(VkCommandBuffer cbh, uint32_t frameIndex);

        void cmdWrite(VkCommandBuffer cbh, uint32_t frameIndex, uint32_t slot, VkPipelineStageFlagBits stage);

        /**
         * @return milliseconds of slot i relative to slot 0, or nullopt when the results are not available yet
         * (non-blocking). Slots never written in that frame are not reported.
         */
        [[nodiscard]] std::optional<std::vector<double>> fetchMilliseconds(uint32_t frameIndex) const;

    protected:
        void init() override;

        void cleanup() override;
    };
} // namespace merutilm::vkh
