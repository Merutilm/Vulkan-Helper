//
// Created by Merutilm on 2025-07-10.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once
#include <vulkan-helper/engine/buffer/HostDataObject.hpp>
#include <vulkan-helper/engine/context/BufferContext.hpp>
#include <vulkan-helper/engine/manage/HostDataObjectManager.hpp>
#include <vulkan-helper/engine/wrapped/BufferLocalization.hpp>
#include <vulkan-helper/handle/CoreHandler.hpp>

namespace merutilm::vkh {
    struct BufferImageContextUtils;

    class BufferObject : public CoreHandler {
        HostDataObject hostDataObject;
        VkBufferUsageFlags bufferUsage;
        std::variant<BufferContext, MultiframeBufferContext> bufferContext = {};
        BufferLocalization bufferLocalization;
        bool localized = false;
        const bool multiframeEnabled;

        /** It replaces the buffer when it is localized or exposed. */
        friend struct BufferImageContextUtils;

    public:
        explicit BufferObject(Core &core, HostDataObjectManager &&dataManager, VkBufferUsageFlags bufferUsage,
                               BufferLocalization bufferLocalization, bool multiframeEnabled);

        ~BufferObject() override;

        void reloadBuffer();

        BufferObject(const BufferObject &) = delete;

        BufferObject &operator=(const BufferObject &) = delete;

        BufferObject(BufferObject &&) = delete;

        BufferObject &operator=(BufferObject &&) noexcept = delete;

        [[nodiscard]] MultiframeBufferContext &getBufferContextMF() {
            if (multiframeEnabled) return std::get<MultiframeBufferContext>(bufferContext);
            throw exception_invalid_state("current object is not multiframed");
        }

        [[nodiscard]] const MultiframeBufferContext &getBufferContextMF() const {
            if (multiframeEnabled) return std::get<MultiframeBufferContext>(bufferContext);
            throw exception_invalid_state("current object is not multiframed (const)");
        }

        [[nodiscard]] const BufferContext &getBufferContextMF(const uint32_t frameIndex) const {
            if (multiframeEnabled) return std::get<MultiframeBufferContext>(bufferContext)[frameIndex];
            throw exception_invalid_state("current object is not multiframed");
        }
        [[nodiscard]] BufferContext &getBufferContext() {
            if (!multiframeEnabled) return std::get<BufferContext>(bufferContext);
            throw exception_invalid_state("current object is multiframed");
        }

        [[nodiscard]] const BufferContext &getBufferContext() const {
            if (!multiframeEnabled) return std::get<BufferContext>(bufferContext);
            throw exception_invalid_state("current object is multiframed (const)");
        }

        void update() const;

        void update(uint32_t target) const;

        void updateMF(uint32_t frameIndex) const;

        void updateMF(uint32_t frameIndex, uint32_t target) const;

        void checkFinalizedBeforeUpdate() const;

        [[nodiscard]] HostDataObject & getHostObject() { return hostDataObject; }

        [[nodiscard]] const HostDataObject & getHostObject() const { return hostDataObject; }

        [[nodiscard]] bool isLocalized() const { return localized; }

        [[nodiscard]] bool isMultiframe() const { return multiframeEnabled; }


    protected:
        void init() override;

        void cleanup() override;
    };

}
