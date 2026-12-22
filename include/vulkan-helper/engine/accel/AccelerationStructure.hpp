//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#pragma once
#include <span>
#include <vulkan-helper/core/Core.hpp>
#include <vulkan-helper/engine/context/BufferContext.hpp>
#include <vulkan-helper/handle/CoreHandler.hpp>

namespace merutilm::vkh {

    /**
     * An acceleration structure and the buffer holding it. Created at a fixed size (from the build sizes query);
     * the same object can be rebuilt any number of times with inputs that fit that size.
     */
    struct AccelerationStructureContext {
        VkAccelerationStructureKHR handle = VK_NULL_HANDLE;
        VkAccelerationStructureTypeKHR type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
        BufferContext buffer = {};
        VkDeviceAddress address = 0; // what TLAS instances reference (BLAS)

        [[nodiscard]] bool valid() const { return handle != VK_NULL_HANDLE; }

        [[nodiscard]] VkDeviceSize size() const { return buffer.bufferSize; }

        static AccelerationStructureContext createContext(Core &core, VkAccelerationStructureTypeKHR type,
                                                          VkDeviceSize size);

        /** Not synchronized: the caller makes sure no pending command uses it. Resets ctx. */
        static void destroyContext(Core &core, AccelerationStructureContext &ctx);
    };

    /** One triangle geometry of a BLAS. Buffers need AccelerationStructureUtils::GEOMETRY_INPUT_USAGE. */
    struct TriangleGeometry {
        VkDeviceAddress vertexAddress = 0;     // first vertex (alignment: vertex component size)
        VkDeviceSize vertexStride = 0;
        uint32_t maxVertex = 0;                // highest vertex index the indices reference
        VkFormat vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        VkDeviceAddress indexAddress = 0;      // first index (alignment: index size)
        VkIndexType indexType = VK_INDEX_TYPE_UINT32;
        uint32_t primitiveCount = 0;
        VkGeometryFlagsKHR flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    };

    /**
     * Stateless helpers over VK_KHR_acceleration_structure (function pointers from LogicalDevice).
     *
     * Typical BLAS flow: getBlasBuildSizes -> createContext(accelerationStructureSize) -> cmdBuildBlas with a scratch
     * address (aligned with alignScratch) -> optional compaction (AccelerationStructureCompactionQuery).
     * Synchronization stays with the caller: geometry writes -> (SHADER_READ, ACCELERATION_STRUCTURE_BUILD) before a
     * build; ACCELERATION_STRUCTURE_WRITE -> ACCELERATION_STRUCTURE_READ before a TLAS build or a ray query.
     */
    class AccelerationStructureUtils {
    public:
        static constexpr VkBufferUsageFlags GEOMETRY_INPUT_USAGE =
                VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        static constexpr VkBufferUsageFlags SCRATCH_USAGE =
                VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

        AccelerationStructureUtils() = delete;

        [[nodiscard]] static VkPhysicalDeviceAccelerationStructurePropertiesKHR getProperties(Core &core);

        /** Rounds a scratch offset / size up to minAccelerationStructureScratchOffsetAlignment. */
        [[nodiscard]] static VkDeviceSize alignScratch(Core &core, VkDeviceSize value);

        [[nodiscard]] static VkAccelerationStructureBuildSizesInfoKHR getBlasBuildSizes(
                Core &core, const TriangleGeometry &geometry, VkBuildAccelerationStructureFlagsKHR flags);

        static void cmdBuildBlas(Core &core, VkCommandBuffer cbh, const TriangleGeometry &geometry,
                                 VkBuildAccelerationStructureFlagsKHR flags, const AccelerationStructureContext &dst,
                                 VkDeviceAddress scratch);

        [[nodiscard]] static VkAccelerationStructureBuildSizesInfoKHR getTlasBuildSizes(
                Core &core, uint32_t maxInstances, VkBuildAccelerationStructureFlagsKHR flags);

        /**
         * instances: device address of VkAccelerationStructureInstanceKHR[instanceCount] (16-byte aligned).
         * updateSource: refit from this TLAS (needs ALLOW_UPDATE on both builds and the same instance count),
         * nullptr = full build.
         */
        static void cmdBuildTlas(Core &core, VkCommandBuffer cbh, VkDeviceAddress instances, uint32_t instanceCount,
                                 VkBuildAccelerationStructureFlagsKHR flags, const AccelerationStructureContext &dst,
                                 VkDeviceAddress scratch, const AccelerationStructureContext *updateSource = nullptr);

        /** Instance with a translation-only transform (row-major 3x4). */
        [[nodiscard]] static VkAccelerationStructureInstanceKHR makeInstance(
                const AccelerationStructureContext &blas, const glm::vec3 &translation, uint32_t customIndex = 0,
                uint8_t mask = 0xFF, VkGeometryInstanceFlagsKHR flags = 0);

        /** Instance with a full transform (row-major 3x4, e.g. rotation * scale | translation). */
        [[nodiscard]] static VkAccelerationStructureInstanceKHR makeInstance(
                const AccelerationStructureContext &blas, const VkTransformMatrixKHR &transform, uint32_t customIndex = 0,
                uint8_t mask = 0xFF, VkGeometryInstanceFlagsKHR flags = 0);

        static void cmdCopyCompacted(Core &core, VkCommandBuffer cbh, const AccelerationStructureContext &src,
                                     const AccelerationStructureContext &dst);
    };

    /**
     * Compacted-size queries for BLAS compaction: build with ALLOW_COMPACTION, cmdReset + cmdWrite after the builds
     * (with an AS_WRITE -> AS_READ barrier in between), wait, fetch, create the compact contexts, cmdCopyCompacted.
     */
    class AccelerationStructureCompactionQuery final : public CoreHandler {
        VkQueryPool pool = VK_NULL_HANDLE;
        uint32_t capacity;

    public:
        explicit AccelerationStructureCompactionQuery(Core &core, uint32_t capacity);

        ~AccelerationStructureCompactionQuery() override;

        AccelerationStructureCompactionQuery(const AccelerationStructureCompactionQuery &) = delete;

        AccelerationStructureCompactionQuery &operator=(const AccelerationStructureCompactionQuery &) = delete;

        AccelerationStructureCompactionQuery(AccelerationStructureCompactionQuery &&) = delete;

        AccelerationStructureCompactionQuery &operator=(AccelerationStructureCompactionQuery &&) = delete;

        [[nodiscard]] uint32_t getCapacity() const { return capacity; }

        void cmdReset(VkCommandBuffer cbh, uint32_t first, uint32_t count) const;

        /** Writes the compacted size of structures[i] into query first + i. */
        void cmdWrite(VkCommandBuffer cbh, std::span<const VkAccelerationStructureKHR> structures, uint32_t first) const;

        /** Waits for the results (the writing submission must have been submitted). */
        [[nodiscard]] std::vector<VkDeviceSize> fetch(uint32_t first, uint32_t count) const;

    protected:
        void init() override;

        void cleanup() override;
    };
} // namespace merutilm::vkh
