cmake_minimum_required(VERSION 3.20)
project(Matching_Pathplanning LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Platform compiler warnings & options
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
    add_compile_options("$<$<CONFIG:Release>:-O3>")
elseif (MSVC)
    add_compile_options(/W4 /EHsc /bigobj)
    add_compile_options("$<$<CONFIG:Release>:/O2>")
endif()

# Global include directory
set(MATCHING_PATHPLANNING_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Core library
add_subdirectory(src)

# Options for demo app & testing
option(BUILD_APP "Build standalone runner application" ON)
if (BUILD_APP)
    add_subdirectory(app)
endif()

option(BUILD_TESTS "Build test suite" ON)
if (BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
