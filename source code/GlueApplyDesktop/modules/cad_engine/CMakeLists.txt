add_library(cad_engine STATIC
    src/step_reader.cpp
    src/face_picker.cpp
    src/spatial_filter.cpp
    src/dispense_geometry_extractor.cpp
    src/hlr_projector.cpp
    src/view_projector.cpp
    src/dxf_exporter.cpp
)

target_include_directories(cad_engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_libraries(cad_engine PUBLIC
    shared_types
    ${OpenCASCADE_LIBRARIES}
)

target_compile_features(cad_engine PUBLIC cxx_std_20)

