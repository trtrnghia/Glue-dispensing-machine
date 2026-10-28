add_executable(glue_export_cli sample_runner.cpp)

target_include_directories(glue_export_cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/shared_types/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/cad_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/vision_generator/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/matcher_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/motion_dispatcher/include
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_libraries(glue_export_cli PRIVATE
    cad_engine
    vision_generator
    matcher_engine
    motion_dispatcher
    shared_types
    ${OpenCASCADE_LIBRARIES}
    ${OpenCV_LIBRARIES}
)

target_compile_features(glue_export_cli PRIVATE cxx_std_20)
