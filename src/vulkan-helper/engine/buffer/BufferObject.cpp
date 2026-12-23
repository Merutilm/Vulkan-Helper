//
// Created by Merutilm on 2025-07-10.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#include <vulkan-helper/engine/buffer/BufferObject.hpp>

#include <cstring>

namespace merutilm::vkh {


    BufferObject::BufferObject(Core &core, HostDataObjectManager &&dataManager, const VkBufferUsageFlags bufferUsage,
                               const BufferLocalization bufferLocalization, const bool multiframeEnabled) :
        CoreHandler(core), hostDataObject(HostDataObject(std::move(dataManager))), bufferUsage(bufferUsage),
        bufferLocalization(bufferLocalization), multiframeEnabled(multiframeEnabled) {
        BufferObject::init();
    }

    BufferObject::~BufferObject() { BufferObject::cleanup(); }


    void BufferObject::reloadBuffer() {
        BufferObject::cleanup();
        BufferObject::init();
    }

    void BufferObject::update() const {
        checkFinalizedBeforeUpdate(getBufferContext());
        memcpy(getBufferContext().mappedMemory, hostDataObject.getData().data(), hostDataObject.getTotalSizeByte());
    }

    void BufferObject::update(const uint32_t target) const {
        checkFinalizedBeforeUpdate(getBufferContext());
        const uint32_t offset = hostDataObject.getOffset(target);
        const uint32_t size = hostDataObject.getStride(target) * hostDataObject.getElementCount(target);
        memcpy(getBufferContext().mappedMemory + offset, hostDataObject.getData().data() + offset, size);
    }

    void BufferObject::updateMF(const uint32_t frameIndex) const {
        checkFinalizedBeforeUpdate(getBufferContextMF(frameIndex));
        memcpy(getBufferContextMF(frameIndex).mappedMemory, hostDataObject.getData().data(),
               hostDataObject.getTotalSizeByte());
    }

    void BufferObject::updateMF(const uint32_t frameIndex, const uint32_t target) const {
        checkFinalizedBeforeUpdate(getBufferContextMF(frameIndex));
        const uint32_t offset = hostDataObject.getOffset(target);
        const uint32_t size = hostDataObject.getStride(target) * hostDataObject.getElementCount(target);
        memcpy(getBufferContextMF(frameIndex).mappedMemory + offset, hostDataObject.getData().data() + offset, size);
    }

    void BufferObject::checkFinalizedBeforeUpdate(const BufferContext &context) {
        if (context.localized) {
            throw exception_invalid_state(
                    "BufferObject::updateMF() This bufferObject is already been localized. It cannot be modified.");
        }
    }


    void BufferObject::init() {
        const uint32_t size = hostDataObject.getTotalSizeByte();

        VkBufferUsageFlags localizeFlags = 0;

        switch (bufferLocalization) {
            using enum BufferLocalization;
            case BIDIRECTIONAL:
            case UNIDIRECTIONAL:
                localizeFlags = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
                break;
            case ALWAYS_EXPOSED:
                localizeFlags = 0;
                break;
        }

        const BufferInitInfo info{
                .size = size,
                .usage = bufferUsage | localizeFlags,
                .properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                .localization = bufferLocalization,
        };

        if (multiframeEnabled) {
            bufferContext = BufferContext::createMultiframeContext(core, info);
            BufferContext::mapMemory(core, getBufferContextMF());
        } else {
            bufferContext = BufferContext::createContext(core, info);
            BufferContext::mapMemory(core, getBufferContext());
        }
    }

    void BufferObject::cleanup() {
        if (multiframeEnabled) {
            BufferContext::destroyContext(core, getBufferContextMF());
        } else {
            BufferContext::destroyContext(core, getBufferContext());
        }
    }
} // namespace merutilm::vkh
