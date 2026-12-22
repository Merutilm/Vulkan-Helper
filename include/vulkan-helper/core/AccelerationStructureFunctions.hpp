//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include <vulkan-helper/base/pch.hpp>
#include <vulkan-helper/base/exception.hpp>

namespace merutilm::vkh {

    /**
     * VK_KHR_acceleration_structure entry points. The loader does not export extension commands, so they are fetched
     * with vkGetDeviceProcAddr once the device exists (LogicalDevice does this when the accelerationStructure feature
     * is requested).
     */
    struct AccelerationStructureFunctions {
        PFN_vkCreateAccelerationStructureKHR create = nullptr;
        PFN_vkDestroyAccelerationStructureKHR destroy = nullptr;
        PFN_vkGetAccelerationStructureBuildSizesKHR getBuildSizes = nullptr;
        PFN_vkGetAccelerationStructureDeviceAddressKHR getDeviceAddress = nullptr;
        PFN_vkCmdBuildAccelerationStructuresKHR cmdBuild = nullptr;
        PFN_vkCmdWriteAccelerationStructuresPropertiesKHR cmdWriteProperties = nullptr;
        PFN_vkCmdCopyAccelerationStructureKHR cmdCopy = nullptr;

        [[nodiscard]] bool loaded() const { return create != nullptr; }

        static AccelerationStructureFunctions load(const VkDevice device) {
            AccelerationStructureFunctions f;
            auto get = [device](const char *name) {
                const PFN_vkVoidFunction fn = vkGetDeviceProcAddr(device, name);
                if (fn == nullptr) {
                    throw exception_init(std::format("{} is not available (VK_KHR_acceleration_structure enabled?)", name));
                }
                return fn;
            };
            f.create = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(get("vkCreateAccelerationStructureKHR"));
            f.destroy = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(get("vkDestroyAccelerationStructureKHR"));
            f.getBuildSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(
                    get("vkGetAccelerationStructureBuildSizesKHR"));
            f.getDeviceAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(
                    get("vkGetAccelerationStructureDeviceAddressKHR"));
            f.cmdBuild = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(
                    get("vkCmdBuildAccelerationStructuresKHR"));
            f.cmdWriteProperties = reinterpret_cast<PFN_vkCmdWriteAccelerationStructuresPropertiesKHR>(
                    get("vkCmdWriteAccelerationStructuresPropertiesKHR"));
            f.cmdCopy = reinterpret_cast<PFN_vkCmdCopyAccelerationStructureKHR>(get("vkCmdCopyAccelerationStructureKHR"));
            return f;
        }
    };
} // namespace merutilm::vkh
