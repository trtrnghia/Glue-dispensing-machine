# Knowledge Gaps, Conflicting Evidence & Open Questions — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** Repository Source Code, Firmware, Dissertation

---

## 1. Identified Knowledge Gaps & Unverified Points

| Gap ID | Topic / Component | Description of Gap | Severity | Recommended Next Verification Step |
| :--- | :--- | :--- | :--- | :--- |
| `GAP-01` | **Physical Hardware Execution Verification** | The repository contains complete hardware CAD models, wiring schematics, and firmware files. While the video benchmark (`conveyor_workpiece_inspection.mp4`) verifies vision and kinematics runtime behavior, active physical motor execution on a connected MKS Gen L board via serial port has not been observed in this session. | Medium | Connect physical MKS Gen L via USB UART, run `GcodeExecute.exe --port COMx`, and measure physical step pulse timing using a logic analyzer or oscilloscope. |
| `GAP-02` | **Zero G-Code MCU Firmware Implementation** | The 36-byte binary `RobotPoint` streaming protocol is mathematically specified and tested in simulation, but the checked-in firmware in `Marlin-2.1.2.5` uses standard RS-274 ASCII G-code parsing. | Medium | Inspect if a custom Marlin branch or separate binary receiver firmware exists for the ATmega2560, or implement the binary packet decoder in `Marlin/src/gcode/gcode.cpp`. |
| `GAP-03` | **Specific Adhesive Rheology Parameters** | While early shutoff $\Delta L$ ($1.0 - 1.5$ mm) and dwell delays ($18$ ms open, $22$ ms close) are documented, viscosity curves ($\eta$ vs shear rate $\dot{\gamma}$) and operating temperature ranges for specific commercial adhesives (e.g. Loctite, Dow Corning) are not checked into the repository. | Low | Perform rheometer testing on candidate adhesives and create a lookup table mapping viscosity (cP) to $\Delta L$ advance distance. |

---

## 2. Conflicting Evidence Log

### `CONFLICT-01`: Unit Test Count Discrepancy
- **Evidence Source A:** Dissertation text (`generate_datn_docx.py:801-808`):
  *"Bộ kiểm thử tự động bằng framework GoogleTest trong thư mục tests/ đã chạy thành công 100% (12/12 test case passed)..."*
- **Evidence Source B:** C++ GoogleTest source code (`GlueApplyDesktop/tests/`):
  The checked-in test suite contains **31 automated tests** across 5 test suites (`test_cad_engine.cpp`: 11, `test_vision_matcher.cpp`: 6, `test_coordinate_motion.cpp`: 7, `test_job_package.cpp`: 4, `test_end_to_end.cpp`: 3).
- **Resolution / Determination:**
  Source B (`VERIFIED_STATIC` & `VERIFIED_RUNTIME`) represents the current truth. The thesis document was authored at an earlier project milestone when only 12 tests were written. Subsequent development added 19 additional tests to cover body rotation, orthographic views, concentric circles, and DXF compliance.

---

### `CONFLICT-02`: Role of `Matching_Pathplanning` Folder
- **Evidence Source A:** `source code/Matching_Pathplanning/README.md` describes a modular C++ library handling detection, matching, and path planning.
- **Evidence Source B:** Inspection of `source code/Matching_Pathplanning/src/path_planning/dispensing_planner.cpp:14-32` reveals that methods are empty skeletons returning `common::Status::success()`. The real production implementation exists in `GlueApplyDesktop/modules/`.
- **Resolution / Determination:**
  `Matching_Pathplanning` was an early architectural prototype. `GlueApplyDesktop` is the authoritative production codebase.
