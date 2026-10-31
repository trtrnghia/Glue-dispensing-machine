# Implementation Status & Feature Matrix — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** Checked-in Source Code, Test Suites, CAD Files, Firmware Configurations

---

## 1. Feature Implementation Matrix

| Subsystem | Feature / Capability | Implementation Status | Evidence / Test Reference |
| :--- | :--- | :--- | :--- |
| **CAD Engine** | STEP AP214/AP242 B-Rep ingestion | `VERIFIED_RUNTIME` | `StepReader.cpp:28-115`, `test_cad_engine.cpp:15` |
| **CAD Engine** | Volumetric centroid calculation | `VERIFIED_RUNTIME` | `StepReader.cpp:139-159`, `test_cad_engine.cpp:115` |
| **CAD Engine** | 3D Rigid body rotation around centroid | `VERIFIED_RUNTIME` | `StepReader.cpp:172-196`, `test_cad_engine.cpp:140` |
| **CAD Engine** | Planar face picking & local frame | `VERIFIED_RUNTIME` | `FacePicker.cpp:22-79`, `test_cad_engine.cpp:45` |
| **CAD Engine** | Spatial edge filtering ($\pm 0.05$ mm) | `VERIFIED_RUNTIME` | `SpatialFilter.cpp:16-100`, `test_cad_engine.cpp:70` |
| **CAD Engine** | Continuous greedy toolpath chaining | `VERIFIED_RUNTIME` | `dispense_geometry_extractor.cpp:99-172` |
| **CAD Engine** | Hidden Line Removal (HLR) silhouettes | `VERIFIED_RUNTIME` | `HlrProjector.cpp:18-120`, `test_cad_engine.cpp:95` |
| **CAD Engine** | Standard orthographic view projection | `VERIFIED_RUNTIME` | `ViewProjector.cpp:78-290`, `test_cad_engine.cpp:210` |
| **CAD Engine** | HALCON XLD-compliant DXF export | `VERIFIED_RUNTIME` | `DxfExporter.cpp:110-300`, `test_cad_engine.cpp:315` |
| **Vision Generator** | Anti-aliased synthetic raster rendering | `VERIFIED_RUNTIME` | `RasterGenerator.cpp:106-373`, `test_vision_matcher.cpp:15` |
| **Vision Generator** | 3-level Gaussian pyramid feature trainer | `VERIFIED_RUNTIME` | `TemplateTrainer.cpp:9-115`, `test_vision_matcher.cpp:45` |
| **Matcher Engine** | Rotation-invariant gradient matching $[0, 360^\circ)$| `VERIFIED_RUNTIME` | `ShapeMatcher.cpp:121-283`, `test_vision_matcher.cpp:90` |
| **Matcher Engine** | Sub-pixel parabolic peak interpolation | `VERIFIED_RUNTIME` | `shape_matcher.cpp:245-265`, `temp.py:1-48` |
| **Matcher Engine** | Tilt & boundary safety interlock gate | `VERIFIED_RUNTIME` | `TiltRejector.cpp:8-70`, `test_vision_matcher.cpp:165` |
| **Motion Dispatcher**| 4-frame coordinate transformation | `VERIFIED_RUNTIME` | `coordinate_transform.hpp:50-120`, `test_coordinate_motion.cpp:15` |
| **Motion Dispatcher**| Planar hand-eye homography ($H_{cam\_robot}$)| `VERIFIED_RUNTIME` | `CoordinateMapper.cpp:62-85`, `test_coordinate_motion.cpp:65` |
| **Motion Dispatcher**| RS-274 G-code synthesis | `VERIFIED_RUNTIME` | `GcodeGenerator.cpp:62-110`, `test_coordinate_motion.cpp:115` |
| **Motion Dispatcher**| Early valve shutoff ($\Delta L$) compensation | `VERIFIED_RUNTIME` | `GcodeGenerator.cpp:148-176`, `test_coordinate_motion.cpp:170` |
| **Motion Dispatcher**| Workspace envelope safety validation | `VERIFIED_RUNTIME` | `GcodeGenerator.cpp:10-55`, `test_coordinate_motion.cpp:115` |
| **Job Archive** | Standalone Job Package export & import | `VERIFIED_RUNTIME` | `job_config.cpp:260-350`, `test_job_package.cpp:80` |
| **Desktop GUI** | Qt6 dark interface & OCCT 3D viewport | `VERIFIED_RUNTIME` | `app/main_window.cpp:1-697`, `app/cad_viewer.cpp:1-603` |
| **Conveyor Tracking**| Subpixel multi-object tracking & drift comp | `VERIFIED_RUNTIME` | `testhalcon/test.py:560-605`, verified on 300 frames |
| **Conveyor Tracking**| Single-nozzle FSM (Right-to-Left priority) | `VERIFIED_RUNTIME` | `testhalcon/test.py:640-688`, 8 parts completed in 10s |
| **Serial Host** | Win32 low-latency G-code streaming (250k baud)| `VERIFIED_RUNTIME` | `Marlin-2.1.2.5/GcodeExecute.cpp:148-530` |
| **Firmware** | RAMPS 1.4 / MKS Gen L Marlin 2.1.2.5 config | `VERIFIED_STATIC` | `Marlin/Configuration.h`, `platformio.ini` |
| **Modular Skeleton** | `Matching_Pathplanning` standalone library | `PARTIALLY_IMPLEMENTED`| Skeletons only (`src/path_planning/dispensing_planner.cpp`) |
| **Zero G-Code Binary**| 36-byte `RobotPoint` 1000 Hz binary protocol | `INFERRED` | Structs defined in thesis App. B; serial uses RS-274 |
| **Hardware Enclosure**| 2-level IP54 3D printed electrical cabinet | `VERIFIED_STATIC` | `Cad/Electrical cabinet/build_enclosure.py` |
| **Sensor Expansion** | 3D Laser triangulation surface profiler | `PLANNED` | Proposed future work in dissertation Ch. 5 |
| **Valve Expansion** | 500 Hz Piezoelectric jetting valve | `PLANNED` | Proposed future work in dissertation Ch. 5 |
| **AI Quality Gate** | Post-dispensing deep learning defect inspection| `PLANNED` | Proposed future work in dissertation Ch. 5 |
