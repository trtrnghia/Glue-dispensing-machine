add_executable(glue_tests
    test_cad_engine.cpp
    test_vision_matcher.cpp
    test_coordinate_motion.cpp
    test_job_package.cpp
    test_end_to_end.cpp
)

target_include_directories(glue_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/shared_types/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/cad_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/vision_generator/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/matcher_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/motion_dispatcher/include
)

target_link_libraries(glue_tests PRIVATE
    cad_engine
    vision_generator
    matcher_engine
    motion_dispatcher
    shared_types
    GTest::gtest
    GTest::gtest_main
)

target_compile_features(glue_tests PRIVATE cxx_std_20)

include(GoogleTest)
gtest_discover_tests(glue_tests)
