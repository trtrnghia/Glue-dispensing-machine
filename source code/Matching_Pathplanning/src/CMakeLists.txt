add_library(matching_pathplanning STATIC
    matching_pathplanning.cpp
    detection/detector.cpp
    detection/contour_detector.cpp
    matching/matcher.cpp
    matching/template_matcher.cpp
    path_planning/path_planner.cpp
    path_planning/dispensing_planner.cpp
)

target_include_directories(matching_pathplanning PUBLIC
    $<BUILD_INTERFACE:${MATCHING_PATHPLANNING_INCLUDE_DIR}>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(matching_pathplanning PUBLIC cxx_std_20)
