set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_executable(GlueApplyDesktop
    main.cpp
    main_window.cpp
    main_window.hpp
    cad_viewer.cpp
    cad_viewer.hpp
    sidebar_panel.cpp
    sidebar_panel.hpp
)

target_include_directories(GlueApplyDesktop PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/shared_types/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/cad_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/vision_generator/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/matcher_engine/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../modules/motion_dispatcher/include
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_libraries(GlueApplyDesktop PRIVATE
    cad_engine
    vision_generator
    matcher_engine
    motion_dispatcher
    shared_types
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGLWidgets
    ${OpenCASCADE_LIBRARIES}
    ${OpenCV_LIBRARIES}
)

target_compile_features(GlueApplyDesktop PRIVATE cxx_std_20)
