//
// Created by Claude Opus 5.5 on 2026-12-22.
//

#include <vulkan-helper/engine/accel/AccelerationStructure.hpp>

namespace merutilm::vkh {

    namespace {
        const AccelerationStructureFunctions &functions(Core &core) {
            return core.getLogicalDevice().getAccelerationStructureFunctions();
        }

        VkAccelerationStructureGeometryKHR triangleGeometry(const TriangleGeometry &g) {
            VkAccelerationStructureGeometryTrianglesDataKHR triangles = {
                    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR,
                    .pNext = nullptr,
                    .vertexFormat = g.vertexFormat,
                    .vertexData = {.deviceAddress = g.vertexAddress},
                    .vertexStride = g.vertexStride,
                    .maxVertex = g.maxVertex,
                    .indexType = g.indexType,
                    .indexData = {.deviceAddress = g.indexAddress},
                    .transformData = {.deviceAddress = 0}};
            return VkAccelerationStructureGeometryKHR{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
                                                      .pNext = nullptr,
                                                      .geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR,
                                                      .geometry = {.triangles = triangles},
                                                      .flags = g.flags};
        }

        VkAccelerationStructureGeometryKHR instanceGeometry(const VkDeviceAddress instances) {
            VkAccelerationStructureGeometryInstancesDataKHR data = {
                    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR,
                    .pNext = nullptr,
                    .arrayOfPointers = VK_FALSE,
                    .data = {.deviceAddress = instances}};
            return VkAccelerationStructureGeometryKHR{.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,
                                                      .pNext = nullptr,
                                                      .geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR,
                                                      .geometry = {.instances = data},
                                                      .flags = 0};
        }

        VkAccelerationStructureBuildGeometryInfoKHR buildInfo(const VkAccelerationStructureTypeKHR type,
                                                             const VkBuildAccelerationStructureFlagsKHR flags,
                                                             const VkAccelerationStructureGeometryKHR *geometry) {
            return VkAccelerationStructureBuildGeometryInfoKHR{
                    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR,
                    .pNext = nullptr,
                    .type = type,
                    .flags = flags,
                    .mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR,
                    .srcAccelerationStructure = VK_NULL_HANDLE,
                    .dstAccelerationStructure = VK_NULL_HANDLE,
                    .geometryCount = 1,
                    .pGeometries = geometry,
                    .ppGeometries = nullptr,
                    .scratchData = {.deviceAddress = 0}};
        }

        VkAccelerationStructureBuildSizesInfoKHR querySizes(Core &core,
                                                           const VkAccelerationStructureBuildGeometryInfoKHR &info,
                                                           const uint32_t maxPrimitives) {
            VkAccelerationStructureBuildSizesInfoKHR sizes = {
                    .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR, .pNext = nullptr};
            functions(core).getBuildSizes(core.getLogicalDevice().getLogicalDeviceHandle(),
                                          VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &maxPrimitives,
                                          &sizes);
            return sizes;
        }
    } // namespace

    // ---------------- context ----------------

    AccelerationStructureContext AccelerationStructureContext::createContext(
            Core &core, const VkAccelerationStructureTypeKHR type, const VkDeviceSize size) {
        AccelerationStructureContext ctx;
        ctx.type = type;
        ctx.buffer = BufferContext::createContext(
                core, {.size = size,
                       .usage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |
                                VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                       .properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT});
        const VkAccelerationStructureCreateInfoKHR createInfo = {
                .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR,
                .pNext = nullptr,
                .createFlags = 0,
                .buffer = ctx.buffer.buffer,
                .offset = 0,
                .size = size,
                .type = type,
                .deviceAddress = 0};
        const VkDevice device = core.getLogicalDevice().getLogicalDeviceHandle();
        if (functions(core).create(device, &createInfo, nullptr, &ctx.handle) != VK_SUCCESS) {
            BufferContext::destroyContext(core, ctx.buffer);
            throw exception_init("failed to create acceleration structure");
        }
        const VkAccelerationStructureDeviceAddressInfoKHR addressInfo = {
                .sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR,
                .pNext = nullptr,
                .accelerationStructure = ctx.handle};
        ctx.address = functions(core).getDeviceAddress(device, &addressInfo);
        return ctx;
    }

    void AccelerationStructureContext::destroyContext(Core &core, AccelerationStructureContext &ctx) {
        if (ctx.handle != VK_NULL_HANDLE) {
            functions(core).destroy(core.getLogicalDevice().getLogicalDeviceHandle(), ctx.handle, nullptr);
        }
        if (ctx.buffer.buffer != VK_NULL_HANDLE) {
            BufferContext::destroyContext(core, ctx.buffer);
        }
        ctx = {};
    }

    // ---------------- utils ----------------

    VkPhysicalDeviceAccelerationStructurePropertiesKHR AccelerationStructureUtils::getProperties(Core &core) {
        VkPhysicalDeviceAccelerationStructurePropertiesKHR as = {
                .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR, .pNext = nullptr};
        VkPhysicalDeviceProperties2 props = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &as};
        vkGetPhysicalDeviceProperties2(core.getPhysicalDeviceLoader().getPhysicalDeviceHandle(), &props);
        return as;
    }

    VkDeviceSize AccelerationStructureUtils::alignScratch(Core &core, const VkDeviceSize value) {
        static thread_local VkDeviceSize alignment = 0;
        if (alignment == 0) {
            alignment = std::max<VkDeviceSize>(1, getProperties(core).minAccelerationStructureScratchOffsetAlignment);
        }
        return (value + alignment - 1) / alignment * alignment;
    }

    VkAccelerationStructureBuildSizesInfoKHR AccelerationStructureUtils::getBlasBuildSizes(
            Core &core, const TriangleGeometry &geometry, const VkBuildAccelerationStructureFlagsKHR flags) {
        const VkAccelerationStructureGeometryKHR g = triangleGeometry(geometry);
        const auto info = buildInfo(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, flags, &g);
        return querySizes(core, info, geometry.primitiveCount);
    }

    void AccelerationStructureUtils::cmdBuildBlas(Core &core, const VkCommandBuffer cbh, const TriangleGeometry &geometry,
                                                  const VkBuildAccelerationStructureFlagsKHR flags,
                                                  const AccelerationStructureContext &dst,
                                                  const VkDeviceAddress scratch) {
        const VkAccelerationStructureGeometryKHR g = triangleGeometry(geometry);
        auto info = buildInfo(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, flags, &g);
        info.dstAccelerationStructure = dst.handle;
        info.scratchData.deviceAddress = scratch;
        const VkAccelerationStructureBuildRangeInfoKHR range = {
                .primitiveCount = geometry.primitiveCount, .primitiveOffset = 0, .firstVertex = 0, .transformOffset = 0};
        const VkAccelerationStructureBuildRangeInfoKHR *ranges = &range;
        functions(core).cmdBuild(cbh, 1, &info, &ranges);
    }

    VkAccelerationStructureBuildSizesInfoKHR AccelerationStructureUtils::getTlasBuildSizes(
            Core &core, const uint32_t maxInstances, const VkBuildAccelerationStructureFlagsKHR flags) {
        const VkAccelerationStructureGeometryKHR g = instanceGeometry(0);
        const auto info = buildInfo(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, flags, &g);
        return querySizes(core, info, maxInstances);
    }

    void AccelerationStructureUtils::cmdBuildTlas(Core &core, const VkCommandBuffer cbh, const VkDeviceAddress instances,
                                                  const uint32_t instanceCount,
                                                  const VkBuildAccelerationStructureFlagsKHR flags,
                                                  const AccelerationStructureContext &dst, const VkDeviceAddress scratch,
                                                  const AccelerationStructureContext *updateSource) {
        const VkAccelerationStructureGeometryKHR g = instanceGeometry(instances);
        auto info = buildInfo(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, flags, &g);
        if (updateSource != nullptr) {
            info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
            info.srcAccelerationStructure = updateSource->handle;
        }
        info.dstAccelerationStructure = dst.handle;
        info.scratchData.deviceAddress = scratch;
        const VkAccelerationStructureBuildRangeInfoKHR range = {
                .primitiveCount = instanceCount, .primitiveOffset = 0, .firstVertex = 0, .transformOffset = 0};
        const VkAccelerationStructureBuildRangeInfoKHR *ranges = &range;
        functions(core).cmdBuild(cbh, 1, &info, &ranges);
    }

    VkAccelerationStructureInstanceKHR AccelerationStructureUtils::makeInstance(
            const AccelerationStructureContext &blas, const glm::vec3 &translation, const uint32_t customIndex,
            const uint8_t mask, const VkGeometryInstanceFlagsKHR flags) {
        VkAccelerationStructureInstanceKHR instance = {};
        instance.transform = {{{1, 0, 0, translation.x}, {0, 1, 0, translation.y}, {0, 0, 1, translation.z}}};
        instance.instanceCustomIndex = customIndex & 0xFFFFFFu;
        instance.mask = mask;
        instance.instanceShaderBindingTableRecordOffset = 0;
        instance.flags = flags & 0xFFu;
        instance.accelerationStructureReference = blas.address;
        return instance;
    }

    VkAccelerationStructureInstanceKHR AccelerationStructureUtils::makeInstance(
            const AccelerationStructureContext &blas, const VkTransformMatrixKHR &transform, const uint32_t customIndex,
            const uint8_t mask, const VkGeometryInstanceFlagsKHR flags) {
        VkAccelerationStructureInstanceKHR instance = {};
        instance.transform = transform;
        instance.instanceCustomIndex = customIndex & 0xFFFFFFu;
        instance.mask = mask;
        instance.instanceShaderBindingTableRecordOffset = 0;
        instance.flags = flags & 0xFFu;
        instance.accelerationStructureReference = blas.address;
        return instance;
    }

    void AccelerationStructureUtils::cmdCopyCompacted(Core &core, const VkCommandBuffer cbh,
                                                      const AccelerationStructureContext &src,
                                                      const AccelerationStructureContext &dst) {
        const VkCopyAccelerationStructureInfoKHR info = {.sType = VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR,
                                                         .pNext = nullptr,
                                                         .src = src.handle,
                                                         .dst = dst.handle,
                                                         .mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR};
        functions(core).cmdCopy(cbh, &info);
    }

    // ---------------- compaction query ----------------

    AccelerationStructureCompactionQuery::AccelerationStructureCompactionQuery(Core &core, const uint32_t capacity) :
        CoreHandler(core), capacity(capacity) {
        AccelerationStructureCompactionQuery::init();
    }

    AccelerationStructureCompactionQuery::~AccelerationStructureCompactionQuery() {
        AccelerationStructureCompactionQuery::cleanup();
    }

    void AccelerationStructureCompactionQuery::init() {
        const VkQueryPoolCreateInfo info = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                            .pNext = nullptr,
                                            .flags = 0,
                                            .queryType = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR,
                                            .queryCount = capacity,
                                            .pipelineStatistics = 0};
        if (vkCreateQueryPool(core.getLogicalDevice().getLogicalDeviceHandle(), &info, nullptr, &pool) != VK_SUCCESS) {
            throw exception_init("failed to create compacted-size query pool");
        }
    }

    void AccelerationStructureCompactionQuery::cleanup() {
        vkDestroyQueryPool(core.getLogicalDevice().getLogicalDeviceHandle(), pool, nullptr);
    }

    void AccelerationStructureCompactionQuery::cmdReset(const VkCommandBuffer cbh, const uint32_t first,
                                                        const uint32_t count) const {
        vkCmdResetQueryPool(cbh, pool, first, count);
    }

    void AccelerationStructureCompactionQuery::cmdWrite(const VkCommandBuffer cbh,
                                                        const std::span<const VkAccelerationStructureKHR> structures,
                                                        const uint32_t first) const {
        if (first + structures.size() > capacity) {
            throw exception_invalid_args("compaction query capacity exceeded");
        }
        core.getLogicalDevice().getAccelerationStructureFunctions().cmdWriteProperties(
                cbh, static_cast<uint32_t>(structures.size()), structures.data(),
                VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR, pool, first);
    }

    std::vector<VkDeviceSize> AccelerationStructureCompactionQuery::fetch(const uint32_t first,
                                                                          const uint32_t count) const {
        std::vector<VkDeviceSize> sizes(count);
        if (count == 0) {
            return sizes;
        }
        if (vkGetQueryPoolResults(core.getLogicalDevice().getLogicalDeviceHandle(), pool, first, count,
                                  sizeof(VkDeviceSize) * count, sizes.data(), sizeof(VkDeviceSize),
                                  VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) != VK_SUCCESS) {
            throw exception_invalid_state("failed to read compacted sizes");
        }
        return sizes;
    }
} // namespace merutilm::vkh
