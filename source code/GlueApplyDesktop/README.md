# 3D STEP Dispensing Viewer & Vision-Guided Dispenser

A production-oriented desktop C++20 application bridging 3D CAD design and industrial robotic fluid dispensing. The system converts STEP CAD models (AP214/AP242) into precision vision-guided dispensing toolpaths, trains synthetic edge templates, localizes physical workpieces under camera view, and synthesizes executable RS-274 G-code with pneumatic valve shutoff compensation.

![License](https://img.shields.io/badge/License-Proprietary-blue.svg)
![C++20](https://img.shields.io/badge/C%2B%2B-20-brightgreen.svg)
![OpenCASCADE](https://img.shields.io/badge/OpenCASCADE-7.9.3-orange.svg)
![OpenCV](https://img.shields.io/badge/OpenCV-4.13.0-red.svg)
![Qt6](https://img.shields.io/badge/Qt-6.11.0-green.svg)
![GoogleTest](https://img.shields.io/badge/Tests-26%2F26%20Passing-success.svg)

---

## Architecture & Data Flow

```mermaid
flowchart LR
    subgraph Offline_Desktop_Mode ["OFFLINE / DESKTOP MODE"]
        STEP["STEP CAD Model"] --> BodyRot["Body Center Rotation (Quay quanh tâm body)"]
        BodyRot --> FacePick["Planar Face Selection"]
        FacePick --> Coord["Local Frame (C_face, X, Y)"]
        Coord --> Filter["Spatial Edge Filter (±0.05mm)"]
        Filter --> Toolpaths["Dispense Toolpaths"]
        Coord --> HLR["HLR Silhouette Projection"]
        HLR --> Raster["Synthetic Template Raster"]
        Raster --> Train["Pyramid Feature Extraction"]
        Toolpaths --> Package["Job Package Export"]
        Train --> Package
    end

    subgraph Online_Machine_Mode ["ONLINE / MACHINE MODE"]
        Cam["Machine Camera Frame"] --> Match["Hierarchical Shape Matcher"]
        Package -.-> Match
        Match --> Interlock{"Tilt / Score Gate (>= 0.82)"}
        Interlock -->|Pass| Map["Homography Transform (H_cam_robot)"]
        Interlock -->|Fail| Abort["Emergency Interlock Halt"]
        Map --> Gcode["RS-274 G-Code (Valve Early Shutoff ΔL)"]
        Gcode --> Dispenser["Robotic Gantry Dispenser"]
    end
```

---

## Key Features

1. **CAD Engine & Body Manipulation (OpenCASCADE 7.9.3)**:
   - Robust STEP AP214/AP242 ingestion with B-Rep topology validation.
   - **Body Center Rotation (Xoay vật quanh tâm body)**: Computes volumetric/surface centroid of CAD body (`BRepGProp`), applies rigid body rotations around centroid along $X, Y, Z$ axes (quick $\pm 90^\circ$ buttons or custom angle), and includes orientation reset to original STEP model.
   - Interactive 3D OpenGL viewport (`cad_viewer`) with orbit, pan, zoom, body center marker trihedron, and planar face picking.
   - Spatial edge filtering with user-configurable in-plane tolerance (default $\pm 0.05$ mm).
   - Continuous toolpath chaining converting 3D edges into 2D in-plane polylines and arcs.
   - Hidden Line Removal (HLR) silhouette projection matching optical camera perspective.

2. **Synthetic Vision Generator (OpenCV 4.13.0)**:
   - Direct CAD-to-raster synthesis with configurable resolution ($\text{pixels}/\text{mm}$), border margins, and anti-aliasing.
   - Hierarchical 3-level Gaussian pyramid feature extraction.
   - Normalized edge-gradient direction vectors $(n_x, n_y)$ and magnitude filtering.

3. **Shape Matcher & Safety Interlock**:
   - Rotation-invariant $[0^\circ, 360^\circ)$ coarse-to-fine directional gradient matching.
   - Sub-pixel pose refinement ($< 0.2$ px, $< 0.5^\circ$) in under 45 ms.
   - **Tilt & Distortion Rejection**: Rejects parts with similarity score $< 0.82$, out-of-plane tilting, or boundary violations.
   - **Zero-Tolerance Motion Gate**: downstream motion dispatch is strictly blocked on rejected matches (`MatchRejectedError`).

4. **Coordinate Mapping & Motion Dispatch**:
   - Rigorous spatial conversions across 4 explicit frames: CAD local $\to$ Template pixel $\to$ Camera sensor $\to$ Robot machine mm.
   - Planar camera-to-robot homography calibration ($H_{cam\_robot}$) from fiducial correspondences.
   - **Early Valve Shutoff ($\Delta L$) Compensation**: Closes dispensing valve early while needle traverses remaining distance, bleeding off residual fluid line pressure to eliminate pooling and end-point blobs.
   - Full workspace envelope checking ($X, Y, Z$ limits), rapid/dispense feed rates, and dwell delays.

5. **Self-Contained Job Package**:
   - Standardized portable archive (`job_config.json`, `template_model.png`, `preview.png`, `README.txt`, `dispense_path.json`).

---

## Directory Layout

```
GlueApplyDesktop/
├── CMakeLists.txt              # Root build configuration with OpenCASCADE & Qt6 targets
├── .gitignore                  # Clean ignore rules for builds, IDEs, and logs
├── README.md                   # High-level architecture, badges, quickstart
├── cmake/                      # CMake toolchain helpers
├── bin/                        # Pre-compiled Windows executables
│   ├── GlueApplyDesktop.exe    # Production Qt6 desktop application
│   ├── glue_tests.exe          # Automated GoogleTest suite (26 tests)
│   └── glue_sample_runner.exe  # Standalone pipeline execution tool
├── modules/
│   ├── shared_types/           # Geometric types, JobConfig, MotionConfig, JSON schemas
│   ├── cad_engine/             # StepReader, FacePicker, SpatialFilter, HlrProjector
│   ├── vision_generator/       # RasterGenerator, TemplateTrainer
│   ├── matcher_engine/         # ShapeMatcher, TiltRejector
│   └── motion_dispatcher/      # CoordinateMapper, GcodeGenerator
├── app/                        # Qt6 Desktop GUI application
│   ├── main.cpp                # Application entry point
│   ├── main_window.*           # Main window dock layout & event routing
│   ├── cad_viewer.*            # Native OCCT 3D OpenGL viewport
│   ├── vision_overlay_widget.* # Camera HUD with target bounding box & detection overlays
│   ├── job_panel.*             # CAD file loader, body rotation controls, face selection, toolpath preview
│   ├── vision_panel.*          # Template training & live vision detection controls
│   └── motion_panel.*          # Homography calibration, G-code preview & syntax editor
├── tests/                      # Automated GoogleTest test suite (26 tests)
├── examples/                   # Standalone sample runner & generated artifacts
├── resources/                  # Real STEP models (TOP_LID.step, BOTTOM_LID.step)
└── docs/                       # Complete engineering documentation
    ├── architecture.md         # Detailed module breakdown & data flow
    ├── coordinate_systems.md   # The 4 spatial reference frames & homography math
    ├── vision_pipeline.md      # HLR, pyramid features, normalized gradient matching
    ├── gcode.md                # RS-274 dialect, early valve shutoff math, dwell timings
    ├── job_package.md          # Package directory manifest & JSON schema
    └── build.md                # Compilation, dependencies, and test runner guide
```

---

## Quickstart

### 1. Build using MSYS2 UCRT64 & Ninja
```powershell
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;" + $env:PATH
$src = "G:\My Drive\Project\GLUE01\source code\GlueApplyDesktop"
$build = "$env:LOCALAPPDATA\Temp\glue_build"

cmake -S "$src" -B "$build" -G "Ninja" -DCMAKE_BUILD_TYPE=Release
ninja -C "$build"
```

### 2. Run Automated Test Suite (26/26 Tests Passing)
```powershell
& "$build\tests\glue_tests.exe"
```
```
[==========] 26 tests from 5 test suites ran. (1262 ms total)
[  PASSED  ] 26 tests.
```

### 3. Run Standalone End-to-End Pipeline
```powershell
& "$build\examples\glue_sample_runner.exe"
```

### 4. Launch Desktop GUI Application
```powershell
& "$build\app\GlueApplyDesktop.exe"
```
Or directly from the project directory:
```powershell
& "G:\My Drive\Project\GLUE01\source code\GlueApplyDesktop\bin\GlueApplyDesktop.exe"
```

---

## Detailed Documentation
- [System Architecture & Module Design](docs/architecture.md)
- [Coordinate Systems & Spatial Transformations](docs/coordinate_systems.md)
- [Computer Vision Pipeline & Template Matching](docs/vision_pipeline.md)
- [G-Code Generation & Fluid Valve Timing](docs/gcode.md)
- [Job Package Specification & JSON Schema](docs/job_package.md)
- [Build & Installation Guide](docs/build.md)
