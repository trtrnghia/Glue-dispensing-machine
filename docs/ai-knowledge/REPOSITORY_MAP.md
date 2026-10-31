# Repository Map & Directory Layout — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Root Directory:** `g:\My Drive\Project\GLUE01`  
> **Total Files Surveyed:** 3,736+ files across 5 primary subsystems

---

## 1. Top-Level Directory Taxonomy

```
GLUE01/
├── Cad/                         # Mechanical design, 3D CAD models, Digital Twin (272 files)
│   ├── AR Cycling/              # Actuator assembly models (STEP)
│   ├── Electrical cabinet/      # 2-level electrical control cabinet (build123d script & STEP files)
│   ├── khunggggg/               # Gantry structural frame & aluminum profile CAD models (SolidWorks & STEP)
│   ├── Lienkientai/             # TEVO Tarantula Pro digital twin & component inventory (85 parts, BOM, CAD)
│   ├── PA1/                     # Syringe-driven dispenser design (Phuong an 1)
│   └── PA2/                     # Auger screw volumetric pump dispenser design (Phuong an 2)
│
├── source code/                 # All software, firmware, and vision code (3,452 files)
│   ├── .vscode/                 # IDE workspace configurations (C/C++ properties, launch configs)
│   ├── GlueApplyDesktop/        # Production C++20 / Qt6 / OpenCASCADE desktop application (317 files)
│   │   ├── app/                 # Qt6 GUI widgets, 3D OpenGL viewport, HUD overlays, main window
│   │   ├── cmake/               # CMake helper scripts
│   │   ├── docs/                # Architectural, vision, coordinate, and build documentation
│   │   ├── examples/            # Standalone pipeline runner (sample_runner.cpp)
│   │   ├── modules/             # 5 decoupled C++20 modular libraries
│   │   │   ├── cad_engine/      # StepReader, FacePicker, SpatialFilter, HlrProjector, ViewProjector
│   │   │   ├── matcher_engine/  # ShapeMatcher, TiltRejector
│   │   │   ├── motion_dispatcher/# CoordinateMapper, GcodeGenerator
│   │   │   ├── shared_types/    # Core structs, JobConfig, CoordinateTransform, Logger
│   │   │   └── vision_generator/# RasterGenerator, TemplateTrainer
│   │   ├── resources/           # Production STEP test models (TOP_LID.step, BOTTOM_LID.step)
│   │   └── tests/               # GoogleTest automated test suites (31 unit/integration tests)
│   │
│   ├── Marlin-2.1.2.5/          # Motion controller firmware & host streaming tools (3,050 files)
│   │   ├── Marlin/              # Marlin C++ firmware core, Configuration.h, Configuration_adv.h
│   │   ├── buildroot/           # PlatformIO / Arduino build scripts & tools
│   │   ├── platformio.ini       # PlatformIO build environments for AVR / ATmega2560
│   │   ├── GcodeExecute.cpp     # High-performance Win32 USB UART G-code streaming host tool (778 lines)
│   │   └── GcodeExecute.exe     # Compiled Win32 serial streaming executable
│   │
│   ├── Matching_Pathplanning/   # Modular C++ skeleton library for vision & path planning (47 files)
│   │   ├── include/             # Interface headers (detection, matching, path_planning)
│   │   ├── src/                 # Algorithm skeletons
│   │   ├── app/                 # Standalone test runner (main.cpp)
│   │   └── tests/               # Unit test harness (test_main.cpp)
│   │
│   ├── outputpackage/           # Exported production job package artifacts (12 files)
│   │   ├── glue_dispense_job_back_template_model.dxf  # Workpiece outline CAD DXF for HALCON XLD
│   │   ├── glue_dispense_job_back_glue_paths.json      # 70-point circular dispensing trajectory (R=47.5mm)
│   │   ├── glue_dispense_job_back_template_features.json # Pyramid features (150 features/level)
│   │   ├── glue_dispense_job_back_template_model.png   # 8-bit greyscale synthetic template raster
│   │   ├── glue_dispense_job_back_template_preview.png # RGB annotated verification image
│   │   └── glue_dispense_job_back_halcon_shape_matching_xld.hdev # HALCON verification script
│   │
│   ├── testhalcon/              # Real-time conveyor computer vision & simulation engine (21 files)
│   │   ├── test.py              # 1040-line standalone OpenCV/NumPy subpixel shape matching & FSM simulator
│   │   ├── testhalcon.py        # Python HALCON test script
│   │   ├── testhalcon.hdev      # Official MVTec HALCON HDevelop script for shape matching & path overlay
│   │   └── conveyor_workpiece_inspection_result.mp4 # Rendered execution video with live HUD & nozzle
│   │
│   ├── temp.py                  # Parabolic sub-pixel peak interpolation demonstration script
│   └── conveyor_workpiece_inspection.mp4 # Raw 1080p @ 30 FPS conveyor validation video (783 KB)
│
├── diagrams/                    # Generated high-resolution 300 DPI system & pipeline diagrams (3 files)
├── docs/                        # Complete technical documentation repository
│   └── ai-knowledge/            # 23-document technical knowledge base for AI coding agents
│
├── auto_push.bat                # Git automated synchronization script
├── generate_datn_docx.py        # 975-line dissertation generator producing 70+ page thesis document
├── generate_diagrams.py         # 234-line Matplotlib script generating pipeline & FSM diagrams
├── Do_An_Tot_Nghiep_GLUE01_Dispensing_Machine_Vision.docx # Full 7.4 MB graduation thesis document
├── MANUAL.md                    # Agent cascade execution policy configuration
├── README.md                    # Minimal root repository identifier
├── source code.code-workspace   # Multi-root VS Code workspace file
└── TarantulaPro_AssemblyManual_601.pdf # Factory assembly manual (46 pages)
```

---

## 2. Source Code Inventory & Line Counts

| Subsystem / Path | Primary Language | Line Count | Key Technical Role | Verification Status |
| :--- | :--- | :--- | :--- | :--- |
| `GlueApplyDesktop/modules/shared_types` | C++20 | 1,447 | Geometry contracts, JSON schemas, 4-frame coordinate math | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/modules/cad_engine` | C++20 (OCCT) | 1,894 | STEP reader, centroid rotation, face picking, HLR, DXF export | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/modules/vision_generator`| C++20 (OpenCV)| 576 | Anti-aliased rasterization, 3-level Gaussian pyramid trainer | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/modules/matcher_engine` | C++20 (OpenCV)| 448 | Rotation-invariant gradient matcher, tilt/boundary rejector | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/modules/motion_dispatcher`| C++20 | 357 | Planar homography mapper, G-code generator with $\Delta L$ shutoff | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/app` | C++20 (Qt6) | 3,365 | Industrial dark GUI, native OCCT 3D OpenGL viewport, HUD | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/tests` | C++20 (GTest) | 1,257 | 31 automated unit and integration tests | `VERIFIED_RUNTIME` |
| `GlueApplyDesktop/examples` | C++20 | 164 | Standalone end-to-end pipeline sample runner | `VERIFIED_RUNTIME` |
| `Marlin-2.1.2.5/GcodeExecute.cpp` | C++ (Win32) | 778 | Ultra-low latency serial UART streaming controller (250000 bps) | `VERIFIED_RUNTIME` |
| `testhalcon/test.py` | Python 3 | 1,040 | Sub-pixel gradient matching, multi-object tracker, FSM nozzle HUD | `VERIFIED_RUNTIME` |
| `Cad/Electrical cabinet/build_enclosure.py`| Python (build123d) | 478 | Parametric CAD generator for 2-level IP54 electrical cabinet | `VERIFIED_STATIC` |
| `generate_datn_docx.py` | Python 3 | 975 | Comprehensive graduation thesis generator with 5 chapters | `VERIFIED_STATIC` |
| `generate_diagrams.py` | Python 3 | 234 | 300 DPI high-resolution architecture & FSM diagram generator | `VERIFIED_STATIC` |
