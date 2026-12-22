//
// Created by Merutilm on 2025-08-01.
//

#pragma once
#include <vulkan-helper/base/pch.hpp>

namespace merutilm::vkh {
    struct DescriptorUpdateContext {
        VkWriteDescriptorSet writeSet;
        VkDescriptorBufferInfo bufferInfo;
        VkDescriptorImageInfo imageInfo;
        // acceleration structure writes chain this into writeSet.pNext (the queue is a list: addresses stay valid)
        VkAccelerationStructureKHR accelerationStructure;
        VkWriteDescriptorSetAccelerationStructureKHR accelerationStructureInfo;
    };

    using DescriptorUpdateQueue = std::list<DescriptorUpdateContext>;
}
