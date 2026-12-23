//
// Created by Merutilm on 2025-07-09.
// Modified by Claude Opus 5.6 on 2026-12-23.
//

#pragma once

#include <vulkan-helper/handle/Handler.hpp>
#include "Instance.hpp"
#include "QueueFamilyIndices.hpp"

namespace merutilm::vkh {
    class PhysicalDeviceLoader final : public Handler {

        Instance &instance;

        VkPhysicalDevice physicalDevice = nullptr;
        VkPhysicalDeviceProperties physicalDeviceProperties = {};
        VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties = {};
        VkPhysicalDeviceFeatures physicalDeviceFeatures = {};
        QueueFamilyIndices queueFamilyIndices;
        std::vector<const char *> enabledDeviceExtensions;
        std::vector<VkSurfaceFormatKHR> surfaceFormats;
        VkFormat primarySurfaceFormat = VK_FORMAT_UNDEFINED;

    public:
        explicit PhysicalDeviceLoader(Instance &instance);

        ~PhysicalDeviceLoader() override;

        PhysicalDeviceLoader(const PhysicalDeviceLoader &) = delete;

        PhysicalDeviceLoader &operator=(const PhysicalDeviceLoader &) = delete;

        PhysicalDeviceLoader(PhysicalDeviceLoader &&) = delete;

        PhysicalDeviceLoader &operator=(PhysicalDeviceLoader &&) = delete;

        [[nodiscard]] VkPhysicalDevice getPhysicalDeviceHandle() const { return physicalDevice; }

        [[nodiscard]] const VkPhysicalDeviceProperties &getPhysicalDeviceProperties() const {
            return physicalDeviceProperties;
        }

        [[nodiscard]] const VkPhysicalDeviceMemoryProperties &getPhysicalDeviceMemoryProperties() const {
            return physicalDeviceMemoryProperties;
        }

        [[nodiscard]] const VkPhysicalDeviceFeatures &getPhysicalDeviceFeatures() const {
            return physicalDeviceFeatures;
        }

        [[nodiscard]] VkSurfaceCapabilitiesKHR populateSurfaceCapabilities(VkSurfaceKHR surface) const;


        [[nodiscard]] const QueueFamilyIndices &getQueueFamilyIndices() const { return queueFamilyIndices; }

        /** The required extensions, and the optional extensions supported by the device. */
        [[nodiscard]] const std::vector<const char *> &getEnabledDeviceExtensions() const {
            return enabledDeviceExtensions;
        }

        [[nodiscard]] bool isDeviceExtensionEnabled(std::string_view extension) const;

        [[nodiscard]] const std::vector<VkSurfaceFormatKHR> &getSupportedSurfaceFormats() const {
            return surfaceFormats;
        }

        [[nodiscard]] VkFormat getPrimarySurfaceFormat() const { return primarySurfaceFormat; }


    protected:
        void init() override;

        void cleanup() override;

    private:
        void initToSuitableSurfaceFormat(VkSurfaceKHR surface);

        void initToSuitablePhysicalDevice(VkSurfaceKHR surface);
    };


} // namespace merutilm::vkh
