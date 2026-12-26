add_library(core OBJECT
        Core.cpp
        Instance.cpp
        LogicalDevice.cpp
        MemoryAllocator.cpp
        PhysicalDeviceLoader.cpp
        PipelineCompiler.cpp
        ValidationLayer.cpp
)

target_link_libraries(core PRIVATE
        vkh_dependency
)
