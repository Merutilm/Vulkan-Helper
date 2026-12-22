add_library(engine_accel OBJECT
        AccelerationStructure.cpp
)

target_link_libraries(engine_accel PRIVATE
        vkh_dependency
)