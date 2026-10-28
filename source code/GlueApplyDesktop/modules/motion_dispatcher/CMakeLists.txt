add_library(motion_dispatcher STATIC
    src/coordinate_mapper.cpp
    src/gcode_generator.cpp
)

target_include_directories(motion_dispatcher PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(motion_dispatcher PUBLIC
    shared_types
    ${OpenCV_LIBRARIES}
)

target_compile_features(motion_dispatcher PUBLIC cxx_std_20)

