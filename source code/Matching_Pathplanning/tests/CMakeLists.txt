add_executable(matching_pathplanning_tests
    test_main.cpp
)

target_link_libraries(matching_pathplanning_tests PRIVATE
    matching_pathplanning
)

target_compile_features(matching_pathplanning_tests PRIVATE cxx_std_20)

add_test(NAME pipeline_basic_test COMMAND matching_pathplanning_tests)
