add_library(matcher_engine STATIC
    src/shape_matcher.cpp
    src/tilt_rejector.cpp
)

target_include_directories(matcher_engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(matcher_engine PUBLIC
    shared_types
    ${OpenCV_LIBRARIES}
)

target_compile_features(matcher_engine PUBLIC cxx_std_20)

