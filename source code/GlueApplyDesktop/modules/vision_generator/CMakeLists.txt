add_library(vision_generator STATIC
    src/raster_generator.cpp
    src/template_trainer.cpp
)

target_include_directories(vision_generator PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(vision_generator PUBLIC
    shared_types
    ${OpenCV_LIBRARIES}
)

target_compile_features(vision_generator PUBLIC cxx_std_20)
