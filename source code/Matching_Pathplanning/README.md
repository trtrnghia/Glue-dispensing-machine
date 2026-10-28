# Matching and Detecting and Path Planning Module (GLUE01)

This module is part of the **GLUE01** Glue Dispensing Machine project. It handles part detection, visual matching (template/feature matching), and robotic dispensing trajectory/path planning.

## Project Structure

```text
Matching_Pathplanning/
├── CMakeLists.txt                     # Root CMake configuration
├── README.md                          # Module overview & documentation
├── include/
│   └── matching_pathplanning/
│       ├── matching_pathplanning.hpp  # Master include / Pipeline API
│       ├── common/
│       │   ├── types.hpp              # Shared data types (Points, Pose, Trajectory)
│       │   └── status.hpp             # Error codes and status reporting
│       ├── detection/
│       │   ├── detector.hpp           # Detector interface & base definitions
│       │   └── contour_detector.hpp   # Contour / boundary detection skeleton
│       ├── matching/
│       │   ├── matcher.hpp            # Matcher interface & base definitions
│       │   └── template_matcher.hpp   # Template / shape matching skeleton
│       └── path_planning/
│           ├── path_planner.hpp       # Path planner interface
│           └── dispensing_planner.hpp # Glue dispensing path generation & smoothing
├── src/
│   ├── CMakeLists.txt                 # Core library build definition
│   ├── matching_pathplanning.cpp      # Pipeline coordinator implementation
│   ├── detection/
│   │   ├── detector.cpp
│   │   └── contour_detector.cpp
│   ├── matching/
│   │   ├── matcher.cpp
│   │   └── template_matcher.cpp
│   └── path_planning/
│       ├── path_planner.cpp
│       └── dispensing_planner.cpp
├── app/
│   ├── CMakeLists.txt                 # Standalone demo / runner
│   └── main.cpp                       # Application entry point
└── tests/
    ├── CMakeLists.txt                 # Unit testing configuration
    └── test_main.cpp                  # Test suite skeleton
```

## Module Overview

1. **Detection (`detection/`)**:
   - Locates workpieces, features, or ROI (regions of interest) from raw image data or sensory inputs.
   - Detects contours and boundaries for dispensing candidates.

2. **Matching (`matching/`)**:
   - Performs template matching, keypoint matching, or CAD reference alignment.
   - Computes target pose $(X, Y, \theta)$ with respect to dispensing coordinates.

3. **Path Planning (`path_planning/`)**:
   - Generates dispensing trajectories based on detected workpiece contours and matched models.
   - Handles offset compensation, corner smoothing, dispensing speed, and lead-in/lead-out paths.
