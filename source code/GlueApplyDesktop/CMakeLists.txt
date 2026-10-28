cmake_minimum_required(VERSION 3.20)
project(GlueApplyDesktop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ensure math constants like M_PI and M_PI_2 are defined on Windows MinGW/UCRT
add_compile_definitions(_USE_MATH_DEFINES)

# Platform compiler warnings and optimizations
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations)
    add_compile_options("$<$<CONFIG:Release>:-O3>")
    add_compile_options("$<$<CONFIG:RelWithDebInfo>:-O2>")
elseif (MSVC)
    add_compile_options(/W4 /EHsc /bigobj)
    add_compile_options("$<$<CONFIG:Release>:/O2>")
endif()

# Dummy imported interface targets for optional VTK modules in OpenCASCADE package
set(_occt_vtk_targets
    VTK::CommonCore
    VTK::RenderingCore
    VTK::RenderingFreeType
    VTK::FiltersGeneral
    VTK::InteractionStyle
    VTK::RenderingOpenGL2
    VTK::RenderingGL2PSOpenGL2
    VTK::IOImage
    VTK::ImagingCore
)
foreach(_t ${_occt_vtk_targets})
    if (NOT TARGET ${_t})
        add_library(${_t} INTERFACE IMPORTED)
    endif()
endforeach()

# Dependencies
find_package(OpenCASCADE REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets)
find_package(nlohmann_json REQUIRED)

option(BUILD_TESTING "Build test suite" ON)
if (BUILD_TESTING)
    find_package(GTest REQUIRED)
    enable_testing()
endif()

# Modular library targets
add_subdirectory(modules/shared_types)
add_subdirectory(modules/cad_engine)
add_subdirectory(modules/vision_generator)
add_subdirectory(modules/matcher_engine)
add_subdirectory(modules/motion_dispatcher)

# Main Application
add_subdirectory(app)

# Standalone Examples
add_subdirectory(examples)

# Automated Tests
if (BUILD_TESTING)
    add_subdirectory(tests)
endif()
