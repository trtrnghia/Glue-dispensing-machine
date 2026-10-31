# Change Impact Map & Regression Analysis — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Target Audience:** Autonomous AI Coding Agents modifying or refactoring repository code

---

## 1. Component Modification Impact Matrix

| If You Modify Component / File | Dependent Subsystems | Broken Contracts & Invariants | Required Tests to Run | Primary Regression Risks |
| :--- | :--- | :--- | :--- | :--- |
| **`StepReader`** (`step_reader.cpp`) | `cad_viewer`, `SpatialFilter`, `DispenseGeometryExtractor`, `ViewProjector` | B-Rep shape topology, body center coordinates, bounding box. | `glue_tests.exe --gtest_filter="CadEngineTest.*"` | Coordinate shift in working plane origin; distorted 3D viewer rendering. |
| **`FacePicker`** (`face_picker.cpp`) | `SpatialFilter`, `HlrProjector`, `RasterGenerator` | Outward normal $\hat{\mathbf{n}}$, in-plane basis $(\hat{\mathbf{x}}_{local}, \hat{\mathbf{y}}_{local})$. | `glue_tests.exe --gtest_filter="CadEngineTest.Planar*"` | Mirrored or inverted local coordinates; flipped toolpath direction. |
| **`SpatialFilter`** (`spatial_filter.cpp`)| `DispenseGeometryExtractor`, `dxf_exporter` | Edge acceptance criteria within tolerance $\pm 0.05$ mm. | `glue_tests.exe --gtest_filter="CadEngineTest.Spatial*"` | Internal ribs or vertical features falsely included in dispensing path. |
| **`DispenseGeometryExtractor`** (`dispense_geometry_extractor.cpp`)| `GcodeGenerator`, `DxfExporter`, `JobConfig` | Continuous path ordering, segment connectivity, vertex sampling. | `glue_tests.exe --gtest_filter="CadEngineTest.GluePath*"` | Broken, fragmented paths causing excessive rapid plunge/retract cycles. |
| **`RasterGenerator` / `TemplateTrainer`** (`raster_generator.cpp`, `template_trainer.cpp`)| `ShapeMatcher`, `TiltRejector`, `JobPackage` | Feature coordinate offsets $\Delta u, \Delta v$, normalized gradient magnitudes. | `glue_tests.exe --gtest_filter="VisionMatcherTest.*"` | Matcher fails to locate target; score drops below $0.82$ threshold. |
| **`ShapeMatcher`** (`shape_matcher.cpp`)| `TiltRejector`, `CoordinateMapper`, `test.py` | Estimated pose $(u, v, \theta)$, similarity score $[0, 1]$, subpixel offset. | `glue_tests.exe --gtest_filter="VisionMatcherTest.ShapeMatcher*"` | Angular orientation error; positional drift; downstream motion interlock triggers. |
| **`TiltRejector`** (`tilt_rejector.cpp`)| `CoordinateMapper`, `GcodeGenerator` | Motion dispatch safety gate (`score >= 0.82`, boundary margin). | `glue_tests.exe --gtest_filter="VisionMatcherTest.TiltRejector*"` | **SAFETY CRITICAL:** Disabling may cause physical needle crash into tilted parts. |
| **`CoordinateTransform`** (`coordinate_transform.hpp`)| `CoordinateMapper`, `GcodeGenerator`, `test.py` | 4-frame coordinate mapping math; Homography projection. | `glue_tests.exe --gtest_filter="CoordinateMotionTest.CadToRobot*"` | Geometric scaling error; needle positions completely outside physical workpiece. |
| **`GcodeGenerator`** (`gcode_generator.cpp`)| `GcodeExecute.cpp`, Physical Machine | RS-274 dialect syntax, $\Delta L$ shutoff point interpolation, workspace checks. | `glue_tests.exe --gtest_filter="CoordinateMotionTest.GcodeGenerator*"` | Severe adhesive pooling at endpoints; unretracted rapid collisions. |
| **`GcodeExecute.cpp`** (`Marlin-2.1.2.5/`)| MKS Gen L Controller, USB Serial UART | DTR reset timing, baud rate 250000 bps, cold extrusion `M302 S0`. | Manual hardware test or loopback COM test | Serial communication timeout; cold extrusion lockout in firmware. |
| **`Configuration.h`** (`Marlin/`)| ATmega2560 Firmware, Stepper Motors | `DEFAULT_AXIS_STEPS_PER_UNIT`, feed rates, acceleration limits. | PlatformIO re-flash & dimensional calibration | Metric scaling error (e.g. 100 mm command moves 50 mm or 200 mm). |

---

## 2. Invariant Rules for AI Modifiers

1. **The Coordinate Invariant**: $C_{face}$ is strictly mapped to $(0, 0)$ in CAD local space. Any modification to `FacePicker` or `CoordinateTransform` must guarantee that local origin $(0, 0)$ corresponds to template center $(u_{ref}, v_{ref})$.
2. **The Safety Gate Invariant**: Downstream G-code emission or motion dispatch must unconditionally raise `MatchRejectedError` if `MatchResult::valid == false` or `score < 0.82`. Never introduce fallback moves or default poses when a match fails.
3. **The Early Shutoff Invariant**: The valve shutoff command `M9` must occur at distance $L_{shutoff} = \max(0.0, L_{total} - \Delta L)$, and the dispenser must traverse the remaining $\Delta L$ distance at dispensing feed rate before retracting.
4. **The Cold Extrusion Invariant**: Any serial host connecting to the Marlin motion controller must issue `M302 S0` during the initialization handshake.
