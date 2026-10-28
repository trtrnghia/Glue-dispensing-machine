add_library(shared_types STATIC
    src/job_config.cpp
)

target_include_directories(shared_types PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(shared_types PUBLIC
    ${OpenCV_LIBRARIES}
    nlohmann_json::nlohmann_json
)

target_compile_features(shared_types PUBLIC cxx_std_20)

