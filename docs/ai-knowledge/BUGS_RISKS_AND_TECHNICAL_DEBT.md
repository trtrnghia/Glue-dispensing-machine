# Bugs, Technical Debt & Engineering Risks — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** Repository Source Code, Firmware Configuration, Build Systems

---

## 1. Verified Technical Risks & Mitigations

### `RISK-01`: Cold Extrusion Prevention Lockout in Firmware
- **Severity:** High (Operational Blocker)
- **Component:** `Marlin-2.1.2.5/Marlin/Configuration.h:585`
- **Symptom:** Motion controller silently rejects `G1 E...` extrusion commands or triggers an alarm: `echo: cold extrusion prevented`.
- **Root Cause:** Standard 3D printer firmware compiles with `#define PREVENT_COLD_EXTRUSION` and `#define EXTRUDE_MINTEMP 170`. Because fluid glue is dispensed at ambient room temperature without a heated hotend, the firmware considers the extruder cold.
- **Remediation / Mitigation:**
  The host streamer must unconditionally transmit `M302 S0` upon connection (`GcodeExecute.cpp:368`).
  ```cpp
  std::cout << "[INFO] Disabling cold extrusion check (M302 S0)...\n";
  sendRawCommand("M302 S0", false);
  ```

---

### `RISK-02`: Out-of-Plane Part Tilting & Needle Crash
- **Severity:** Critical (Mechanical Damage Risk)
- **Component:** `modules/matcher_engine/src/tilt_rejector.cpp`
- **Symptom:** Physical workpiece seated unevenly on conveyor belt (tilted $> 2.0^\circ$). Dispensing at nominal $Z_{work} = 1.2$ mm causes needle collision with the elevated part edge.
- **Root Cause:** 2D monocular cameras cannot directly measure out-of-plane pitch and roll angles ($\alpha, \beta$).
- **Remediation / Mitigation:**
  `TiltRejector` monitors gradient dot-product correlation. Because 3D perspective distortion severely reduces 2D edge alignment, out-of-plane tilt $> 2^\circ$ drops the match score below $0.82$. The software throws `MatchRejectedError`, halting motion dispatch immediately.

---

### `RISK-03`: Windows Serial Exclusive Access Locking (`ERROR_ACCESS_DENIED`)
- **Severity:** Medium (Connectivity Fault)
- **Component:** `Marlin-2.1.2.5/GcodeExecute.cpp:148-160`
- **Symptom:** `CreateFileA` returns `INVALID_HANDLE_VALUE` with `GetLastError() == ERROR_ACCESS_DENIED` (Error 5).
- **Root Cause:** Another application (e.g. 3D printer slicer, Arduino IDE serial monitor, or an orphaned background process) holds an open handle to the COM port.
- **Remediation / Mitigation:**
  `Win32Serial::findAvailablePorts()` explicitly detects and tags `(in use)` ports. Operators must ensure background monitoring tasks are terminated.

---

## 2. Identified Technical Debt & Code Dualities

### `DEBT-01`: Architectural Duality Between C++ Desktop and Python Simulation
- **Description:** The project contains two complete implementations of the computer vision and motion planning pipeline:
  1. `GlueApplyDesktop` (C++20 / Qt6 / OpenCASCADE / OpenCV): Production desktop application with 31 passing unit tests.
  2. `testhalcon/test.py` (Python 3 / OpenCV / NumPy): 1040-line standalone video simulation with real-time HUD and conveyor tracking.
- **Impact:** Any algorithmic change made in one environment must be manually ported and verified in the other.
- **Recommended Remediation:** Refactor `GlueApplyDesktop` to ingest live video streams directly via OpenCV `VideoCapture`, retiring the standalone Python simulation script in favor of the unified C++ engine.

---

### `DEBT-02`: `Matching_Pathplanning` Early Skeleton Code
- **Description:** The folder `source code/Matching_Pathplanning` contains clean architectural interfaces (`types.hpp`, `detector.hpp`, `matcher.hpp`, `path_planner.hpp`) but their `.cpp` implementations are minimal skeletons (`src/path_planning/dispensing_planner.cpp:14-32`). The actual production algorithms were fully realized in `GlueApplyDesktop`.
- **Impact:** New developers might mistakenly attempt to build or debug `Matching_Pathplanning` thinking it is the primary engine.
- **Recommended Remediation:** Document in `README.md` that `Matching_Pathplanning` is a legacy/clean-architecture template, and direct all active development to `GlueApplyDesktop`.

---

### `DEBT-03`: Discrepancy in Automated Test Counts
- **Description:** Chapter 5 of the thesis document (`generate_datn_docx.py:801-808`) reports 12 unit tests in `tests/`, whereas the current active C++ test suite in `GlueApplyDesktop/tests/` contains 31 passing unit and integration tests across 5 test suites.
- **Explanation:** The thesis was compiled at an earlier milestone when only 12 tests existed. The codebase was subsequently expanded to 31 tests to cover body rotation, DXF export, and concentric circles.
