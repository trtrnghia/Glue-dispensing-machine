add_executable(matching_pathplanning_app
    main.cpp
)

target_link_libraries(matching_pathplanning_app PRIVATE
    matching_pathplanning
)

target_compile_features(matching_pathplanning_app PRIVATE cxx_std_20)
