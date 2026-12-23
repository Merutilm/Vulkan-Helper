//
// Created by Merutilm on 2025-07-09.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#include <vulkan-helper/base/config.hpp>
#include <vulkan-helper/base/exception.hpp>
#include <vulkan-helper/core/LogicalDevice.hpp>
#include <vulkan-helper/util/Debugger.hpp>
#include <vulkan-helper/util/PhysicalDeviceUtils.hpp>

namespace merutilm::vkh {
    LogicalDevice::LogicalDevice(Instance &instance, PhysicalDeviceLoader &physicalDevice) :
        instance(instance), physicalDevice(physicalDevice) {
        LogicalDevice::init();
    }

    LogicalDevice::~LogicalDevice() { LogicalDevice::cleanup(); }

    void LogicalDevice::queueSubmit(const uint32_t submitCount, const VkSubmitInfo *pSubmits, const VkFence fence) {
        std::scoped_lock lock(queueMutex);
        VkResult result;
        if ((result = vkQueueSubmit(graphicsQueue, submitCount, pSubmits, fence)) != VK_SUCCESS) {
            throw exception_invalid_state("Failed to submit queue! " + std::to_string(result));
        }
    }

    void LogicalDevice::queuePresent(const VkPresentInfoKHR *presentInfo) {
        std::scoped_lock lock(queueMutex);
        const VkResult result = vkQueuePresentKHR(presentQueue, presentInfo);
        if (result == VK_SUBOPTIMAL_KHR || result == VK_ERROR_OUT_OF_DATE_KHR) {
            logger::log("warning : the surface is suboptimal or out of date. your window resizing request is so fast!");
        } else if (result != VK_SUCCESS) {
            throw exception_invalid_state("Failed to present queue! " + std::to_string(result));
        }
    }

    void LogicalDevice::waitDeviceIdle() {
        std::scoped_lock lock(queueMutex);
        vkDeviceWaitIdle(logicalDevice);
    }

    namespace {
        /**
         * Every Vulkan feature struct is {sType, pNext, VkBool32...}. Checks that each requested VkBool32 is supported.
         */
        template<typename T>
        void validateFeatureStruct(const T &requested, const T &supported, const char *structName) {
            constexpr size_t HEADER = offsetof(VkBaseOutStructure, pNext) + sizeof(void *);
            static_assert((sizeof(T) - HEADER) % sizeof(VkBool32) == 0);
            constexpr size_t COUNT = (sizeof(T) - HEADER) / sizeof(VkBool32);
            const auto *req = reinterpret_cast<const VkBool32 *>(reinterpret_cast<const std::byte *>(&requested) + HEADER);
            const auto *sup = reinterpret_cast<const VkBool32 *>(reinterpret_cast<const std::byte *>(&supported) + HEADER);
            for (size_t i = 0; i < COUNT; ++i) {
                if (req[i] == VK_TRUE && sup[i] != VK_TRUE) {
                    throw exception_init(std::format("requested device feature is not supported : {}[{}]", structName, i));
                }
            }
        }

        template<typename T>
        void linkFeature(std::optional<T> &feature, const VkStructureType sType, void **head) {
            if (!feature.has_value()) {
                return;
            }
            feature->sType = sType;
            feature->pNext = *head;
            *head = &*feature;
        }
    } // namespace

    void LogicalDevice::init() {
        // copies; the chain must outlive vkCreateDevice only
        DeviceFeatureRequest requested = instance.getApplicationCreateInfo().deviceFeatures;
        DeviceFeatureRequest supported = requested;

        void *requestedChain = nullptr;
        linkFeature(requested.vulkan11, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &requestedChain);
        linkFeature(requested.vulkan12, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &requestedChain);
        linkFeature(requested.vulkan13, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &requestedChain);
        linkFeature(requested.accelerationStructure,
                    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &requestedChain);
        linkFeature(requested.rayQuery, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR, &requestedChain);

        if (requestedChain != nullptr) {
            void *supportedChain = nullptr;
            linkFeature(supported.vulkan11, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &supportedChain);
            linkFeature(supported.vulkan12, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &supportedChain);
            linkFeature(supported.vulkan13, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &supportedChain);
            linkFeature(supported.accelerationStructure,
                        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &supportedChain);
            linkFeature(supported.rayQuery, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR, &supportedChain);
            VkPhysicalDeviceFeatures2 features2 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
                                                   .pNext = supportedChain,
                                                   .features = {}};
            vkGetPhysicalDeviceFeatures2(physicalDevice.getPhysicalDeviceHandle(), &features2);

            if (requested.vulkan11) validateFeatureStruct(*requested.vulkan11, *supported.vulkan11, "Vulkan11Features");
            if (requested.vulkan12) validateFeatureStruct(*requested.vulkan12, *supported.vulkan12, "Vulkan12Features");
            if (requested.vulkan13) validateFeatureStruct(*requested.vulkan13, *supported.vulkan13, "Vulkan13Features");
            if (requested.accelerationStructure)
                validateFeatureStruct(*requested.accelerationStructure, *supported.accelerationStructure,
                                      "AccelerationStructureFeaturesKHR");
            if (requested.rayQuery) validateFeatureStruct(*requested.rayQuery, *supported.rayQuery, "RayQueryFeaturesKHR");
        }
        bufferDeviceAddressEnabled = requested.requestsBufferDeviceAddress();

        float queuePriority = 1;
        VkDeviceQueueCreateInfo queueCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0,
                .queueFamilyIndex = physicalDevice.getQueueFamilyIndices().graphicsAndComputeFamily.value(),
                .queueCount = 1,
                .pQueuePriorities = &queuePriority,

        };
        const VkDeviceCreateInfo createInfo = {
                .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                .pNext = requestedChain,
                .flags = 0,
                .queueCreateInfoCount = 1,
                .pQueueCreateInfos = &queueCreateInfo,
                .enabledLayerCount = config::ENABLE_VALIDATION ? 1 : 0,
                .ppEnabledLayerNames = config::ENABLE_VALIDATION ? &Debugger::VALIDATION_LAYER : nullptr,
                .enabledExtensionCount = static_cast<uint32_t>(physicalDevice.getEnabledDeviceExtensions().size()),
                .ppEnabledExtensionNames = physicalDevice.getEnabledDeviceExtensions().data(),
                .pEnabledFeatures = &physicalDevice.getPhysicalDeviceFeatures()};

        if (vkCreateDevice(physicalDevice.getPhysicalDeviceHandle(), &createInfo, nullptr, &logicalDevice) !=
            VK_SUCCESS) {
            throw exception_init("failed to create logical device!");
        }
        vkGetDeviceQueue(logicalDevice, physicalDevice.getQueueFamilyIndices().graphicsAndComputeFamily.value(), 0,
                         &graphicsQueue);
        vkGetDeviceQueue(logicalDevice, physicalDevice.getQueueFamilyIndices().presentFamily.value(), 0, &presentQueue);

        if (requested.accelerationStructure && requested.accelerationStructure->accelerationStructure == VK_TRUE) {
            accelerationStructureFunctions = AccelerationStructureFunctions::load(logicalDevice);
        }
    }


    void LogicalDevice::cleanup() {
        std::scoped_lock lock(queueMutex);
        vkDeviceWaitIdle(logicalDevice);
        vkDestroyDevice(logicalDevice, nullptr);
    }
} // namespace merutilm::vkh
