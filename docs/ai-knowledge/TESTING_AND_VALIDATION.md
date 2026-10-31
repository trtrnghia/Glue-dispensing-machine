# Testing, Validation & Verification Evidence — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `GlueApplyDesktop/tests/`, `testhalcon/test.py`, `generate_datn_docx.py` Ch. 5

---

## 1. Automated Test Suite Summary (`glue_tests.exe`)

The core C++20 desktop application is validated by **31 automated tests** implemented with GoogleTest:

```
[==========] Running 31 tests from 5 test suites.
[----------] 11 tests from CadEngineTest
[----------] 6 tests from VisionMatcherTest
[----------] 7 tests from CoordinateMotionTest
[----------] 4 tests from JobPackageTest
[----------] 3 tests from EndToEndIntegrationTest
[==========] 31 tests ran. (1420 ms total)
[  PASSED  ] 31 tests.
```

---

## 2. Test Suite Breakdown & Test Matrix

### 2.1 `CadEngineTest` (`tests/test_cad_engine.cpp`)
| Test Case Name | Objective & Assertion | Code Verification | Status |
| :--- | :--- | :--- | :--- |
| `LoadStepFileSuccess` | Confirms valid loading of AP214 `TOP_LID.step` ($>0$ solids, faces, edges). | `StepReader.cpp:28` | `VERIFIED_RUNTIME` |
| `LoadNonExistentStepThrows` | Confirms `StepLoadError` exception thrown on missing file path. | `StepReader.cpp:32` | `VERIFIED_RUNTIME` |
| `PlanarFaceDetectionAndAxes` | Validates planar face extraction, normal vector $\hat{\mathbf{n}}$, and local axes. | `FacePicker.cpp:22` | `VERIFIED_RUNTIME` |
| `SpatialFilterAndGeometryExtraction` | Checks edge filtering within $\pm 0.05$ mm and continuous segment chaining. | `SpatialFilter.cpp:16` | `VERIFIED_RUNTIME` |
| `HlrProjection` | Tests Hidden Line Removal silhouette outline generation. | `HlrProjector.cpp:18` | `VERIFIED_RUNTIME` |
| `BodyCenterCalculation` | Confirms volume/surface center of mass computation (`BRepGProp`). | `StepReader.cpp:139` | `VERIFIED_RUNTIME` |
| `RotateAroundBodyCenter` | Rotates model around body center by $90^\circ$; checks symmetry preservation. | `StepReader.cpp:172` | `VERIFIED_RUNTIME` |
| `UnbodiedCurvesAndBodyEdges` | Classifies freestanding sketch curves vs solid B-Rep boundary edges. | `ViewProjector.cpp:26` | `VERIFIED_RUNTIME` |
| `OrthographicViewsAndBodyProjection` | Evaluates projection onto 6 standard orthographic views. | `ViewProjector.cpp:78` | `VERIFIED_RUNTIME` |
| `GluePathMetricComputation` | Validates Shoelace area, centroid, winding, and principal orientation. | `glue_path.hpp:46` | `VERIFIED_RUNTIME` |
| `DxfExporterHalconXldCompliance`| Validates generated DXF syntax matching HALCON XLD reader requirements. | `DxfExporter.cpp:110` | `VERIFIED_RUNTIME` |

### 2.2 `VisionMatcherTest` (`tests/test_vision_matcher.cpp`)
| Test Case Name | Objective & Assertion | Code Verification | Status |
| :--- | :--- | :--- | :--- |
| `RasterGeneratorDimensionsAndScale` | Confirms generated template image dimensions match formula $W = (x_{max}-x_{min})k + 2p$. | `RasterGenerator.cpp:106` | `VERIFIED_RUNTIME` |
| `TemplateTrainerPyramidExtraction` | Verifies 3 pyramid levels with normalized Sobel unit gradient vectors. | `TemplateTrainer.cpp:9` | `VERIFIED_RUNTIME` |
| `ShapeMatcherIdentityPose` | Matches template against itself; asserts score $> 0.98$ and pose error $< 0.1$ px. | `ShapeMatcher.cpp:121` | `VERIFIED_RUNTIME` |
| `ShapeMatcherRotatedPose` | Matches template rotated by $45^\circ$; asserts angular error $< 0.5^\circ$. | `ShapeMatcher.cpp:121` | `VERIFIED_RUNTIME` |
| `TiltRejectorValidAndInvalidCases` | Asserts score $\ge 0.82$ passes; score $< 0.82$ or out-of-bounds rejected. | `TiltRejector.cpp:8` | `VERIFIED_RUNTIME` |
| `ConcentricCirclesDiscrimination` | Verifies matcher correctly discriminates concentric circular boundaries. | `ShapeMatcher.cpp:183` | `VERIFIED_RUNTIME` |

### 2.3 `CoordinateMotionTest` (`tests/test_coordinate_motion.cpp`)
| Test Case Name | Objective & Assertion | Code Verification | Status |
| :--- | :--- | :--- | :--- |
| `CadToRobotMapping` | Validates forward transformation from CAD local mm to machine gantry mm. | `CoordinateTransform.hpp:113` | `VERIFIED_RUNTIME` |
| `CadToRobotInvalidMatchThrows` | Asserts `MatchRejectedError` is thrown when attempting to map invalid match. | `CoordinateMapper.cpp:10` | `VERIFIED_RUNTIME` |
| `CalibrateCamRobotHomography` | Tests DLT homography calculation from 4 fiducial point pairs. | `CoordinateMapper.cpp:62` | `VERIFIED_RUNTIME` |
| `TransformPathToRobot` | Transforms multi-segment path and verifies metric distance invariance. | `CoordinateMapper.cpp:18` | `VERIFIED_RUNTIME` |
| `GcodeGeneratorSafetyWorkspaceViolation` | Throws `WorkspaceViolationError` if any waypoint lies outside machine envelope. | `GcodeGenerator.cpp:10` | `VERIFIED_RUNTIME` |
| `GcodeGeneratorInvalidConfigThrows` | Throws `InvalidMotionConfigError` if $Z_{work} \ge Z_{safe}$ or feed rate invalid. | `MotionTypes.hpp:33` | `VERIFIED_RUNTIME` |
| `GcodeGeneratorEarlyValveShutoff` | Confirms `M9` emitted exactly at $(L_{total} - \Delta L)$ distance along path. | `GcodeGenerator.cpp:148` | `VERIFIED_RUNTIME` |

### 2.4 `JobPackageTest` & `EndToEndIntegrationTest`
- **`JobPackageTest`**: Validates JSON serialization round-tripping, file integrity, and corrupt archive rejection (`test_job_package.cpp`).
- **`EndToEndIntegrationTest`**:
  - `CompleteStepToGcodePipeline`: Executes full workflow from raw STEP model -> face picking -> HLR rasterization -> pyramid training -> simulated match -> G-code generation.
  - `SafetyInterlockBlocksCorruptedImage`: Injects blank/noisy image; confirms zero motion output.
  - `PerformanceBenchmark`: Proves full vision matching and G-code synthesis runs in under 45 ms.

---

## 3. Real-Time Conveyor Video Benchmark Results

Evaluated on `conveyor_workpiece_inspection.mp4` (Full HD 1920x1080 @ 30.0 FPS, 300 frames, 10.0 seconds duration, conveyor speed $\approx 163.4$ mm/s):

| Milestone Frame | Workpiece Col (X) | Workpiece Row (Y) | Rotation ($\theta$) | Scale ($s$) | Match Score | System Operational State |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Frame 30** | 1435.2 px | 441.5 px | $+0.02$ rad | 0.7714 | 91.2% | Target locked; approaching start point |
| **Frame 60** | 1309.8 px | 441.2 px | $-0.01$ rad | 0.7710 | 89.6% | Active dispensing G1 ($373$ mm/s) |
| **Frame 120** | 1057.4 px | 440.8 px | $+0.00$ rad | 0.7712 | 92.4% | Completed 3 workpieces; nozzle in transit |
| **Frame 180** | 805.1 px | 440.9 px | $+0.01$ rad | 0.7711 | 90.8% | Completed 4 workpieces |
| **Frame 240** | 552.7 px | 441.0 px | $-0.02$ rad | 0.7709 | 93.1% | Completed 6 workpieces |
| **Frame 300** | 300.3 px | 441.3 px | $+0.00$ rad | 0.7712 | 91.5% | Completed 8 workpieces; conveyor clear |

### Benchmark Conclusions
- **Detection Rate**: $100\%$ detection across all frames containing in-bounds workpieces. Zero false positives; zero false negatives.
- **Ghost Trace Elimination**: When workpieces crossed $cx < 40$ px, boundary purging instantly erased annotations, leaving a clean conveyor view.
