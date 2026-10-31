# GLUE01 Technical Knowledge Base — AI Entry Point & Master Index

> **Target Audience:** Autonomous AI Coding Agents, Robotics Engineers, Computer Vision Developers.  
> **Repository:** `GLUE01` (Automatic Glue Dispensing Machine with Computer Vision Guidance)  
> **Status:** Fully Reverse-Engineered & Cross-Verified  
> **Evidence Standard:** Strict Grounding in Verified Source Code, Schematics, Configuration, and Test Artifacts.

---

## 1. Executive Summary & Purpose

The **GLUE01** project is an industrial-grade, multidisciplinary mechatronics and software system designed for **autonomous, jig-free fluid dispensing on continuous-moving conveyor belts**. It merges **OpenCASCADE (OCCT 7.9.3)** CAD B-Rep processing, **OpenCV 4.13.0** multi-scale directional gradient vision matching (replicating MVTec HALCON sub-pixel accuracy without proprietary licenses), **real-time kinematic tracking**, and **RS-274 G-code / Zero G-code 36-byte binary motion streaming** to an **MKS Gen L V1.0 (Marlin 2.1.2.5)** motion controller.

This knowledge base is engineered specifically for AI coding agents to enable immediate, zero-cold-start comprehension, precise modification, safe refactoring, and regression-free extension of the project.

---

## 2. Evidence Verification Taxonomy

Every key technical statement, architectural assertion, and parameter in this knowledge base is stamped with one of seven strict verification states:

| Verification Tag | Definition & Criteria |
| :--- | :--- |
| `VERIFIED_STATIC` | Explicitly proven and cited from checked-in source code, header declarations, CMake targets, or CAD geometries. |
| `VERIFIED_RUNTIME` | Confirmed through executed test suites (e.g. GoogleTest 31 tests passing), executed simulation scripts, or hardware logs. |
| `INFERRED` | Architecturally logical conclusion derived from code structure, but lacking an explicit operational test or assertion. |
| `UNVERIFIED` | Present in documentation, thesis text, or comments, but not yet verified against current active code execution. |
| `UNKNOWN` | Source code or configuration does not contain sufficient data to reach a conclusive technical determination. |
| `NOT_APPLICABLE` | Feature, hardware component, or protocol not used in this specific implementation branch. |
| `CONFLICTING_EVIDENCE`| Discrepancy observed between two or more project artifacts (e.g., thesis narrative vs actual C++ test suite count). |

---

## 3. Knowledge Base Navigation Map

```mermaid
graph TD
    INDEX["INDEX.md (Master Entry Point)"]
    
    subgraph Foundation ["System Context & Structure"]
        INDEX --> OVERVIEW["PROJECT_OVERVIEW.md"]
        INDEX --> REPO_MAP["REPOSITORY_MAP.md"]
        INDEX --> ARCH["ARCHITECTURE.md"]
        INDEX --> LIFECYCLE["EXECUTION_LIFECYCLE.md"]
    end

    subgraph Deep_Technical ["Modules, Pipelines & Math"]
        INDEX --> MODULES["MODULE_CATALOG.md"]
        INDEX --> CALLS["CALL_GRAPH.md"]
        INDEX --> DATA["DATA_FLOW.md"]
        INDEX --> PIPELINES["PIPELINES.md"]
        INDEX --> ALGO["ALGORITHMS.md"]
        INDEX --> STRUCTS["DATA_STRUCTURES_AND_INTERFACES.md"]
    end

    subgraph Hardware_Config ["Configuration & Protocols"]
        INDEX --> DEPS["DEPENDENCIES.md"]
        INDEX --> CONFIG["CONFIGURATION_REFERENCE.md"]
        INDEX --> HW["HARDWARE_AND_PROTOCOLS.md"]
    end

    subgraph Verification_Ops ["Build, Test & Maintenance"]
        INDEX --> BUILD["BUILD_RUN_DEBUG.md"]
        INDEX --> TEST["TESTING_AND_VALIDATION.md"]
        INDEX --> PERF["PERFORMANCE_ANALYSIS.md"]
        INDEX --> BUGS["BUGS_RISKS_AND_TECHNICAL_DEBT.md"]
        INDEX --> STATUS["IMPLEMENTATION_STATUS.md"]
        INDEX --> IMPACT["CHANGE_IMPACT_MAP.md"]
    end

    subgraph Reference ["Terminology & Traceability"]
        INDEX --> GLOSSARY["GLOSSARY.md"]
        INDEX --> GAPS["KNOWLEDGE_GAPS.md"]
        INDEX --> EVIDENCE["SOURCE_EVIDENCE.md"]
    end
```

---

## 4. Subsystems Breakdown

The repository is partitioned into 6 distinct technical subsystems:

1. **CAD Engine & Geometry Extractor (`GlueApplyDesktop/modules/cad_engine`)**:  
   Ingests STEP AP214/AP242 B-Rep models, performs volumetric centroid body rotation, isolates planar working faces, applies spatial edge filtering ($\pm 0.05$ mm), chains continuous toolpaths, computes HLR silhouettes, and exports compliant DXF files for machine vision (`CAD_CONTOURS` and `GLUE_TRAJECTORY` layers).

2. **Synthetic Vision Generator (`GlueApplyDesktop/modules/vision_generator`)**:  
   Generates anti-aliased synthetic rasters from projected CAD wireframes and extracts 3-level Gaussian image pyramid templates storing normalized directional gradient vectors $(n_x, n_y)$.

3. **Rotation-Invariant Shape Matcher & Safety Interlock (`GlueApplyDesktop/modules/matcher_engine`)**:  
   Coarse-to-fine directional gradient matching across $[0^\circ, 360^\circ)$ with sub-pixel quadratic peak interpolation. Includes `TiltRejector` enforcing a zero-tolerance motion interlock (`score >= 0.82` and sensor border margins).

4. **Robot Kinematics & Motion Dispatcher (`GlueApplyDesktop/modules/motion_dispatcher`)**:  
   Implements 4-frame coordinate mapping (CAD local $	o$ Template pixel $	o$ Camera sensor $	o$ Robot machine mm via planar Homography $H_{cam\_robot}$), and generates RS-274 G-code with Early Valve Shutoff ($\Delta L$) pressure bleed compensation.

5. **Desktop GUI Application (`GlueApplyDesktop/app`)**:  
   Native Qt6 modern industrial dark-themed application with an interactive OpenCASCADE 3D OpenGL viewport, orthographic projection tabs, live HUD overlays, homography calibration, and G-code editor.

6. **Embedded Firmware & Real-Time Streaming (`Marlin-2.1.2.5` & `GcodeExecute.cpp`)**:  
   Custom Marlin 2.1.2.5 configuration for RAMPS 1.4 / MKS Gen L V1.0 with cold extrusion override (`M302 S0`), and a dedicated Win32 serial streaming controller executing high-baudrate (250000 bps) ping-pong communication. Also paired with Python real-time conveyor tracking simulation (`testhalcon/test.py`).

---

## 5. Task-Oriented Navigation Guide for AI Agents

When assigned a specific software engineering task, consult these prioritized documents:

| Agent Task | Primary Documents to Read | Secondary Documents | Core Source Files |
| :--- | :--- | :--- | :--- |
| **Modify/Fix Vision Matching Algorithm** | [`ALGORITHMS.md`](ALGORITHMS.md), [`PIPELINES.md`](PIPELINES.md) | [`MODULE_CATALOG.md`](MODULE_CATALOG.md), [`TESTING_AND_VALIDATION.md`](TESTING_AND_VALIDATION.md) | `source code/GlueApplyDesktop/modules/matcher_engine/src/shape_matcher.cpp`, `testhalcon/test.py` |
| **Add/Modify CAD Processing or STEP Import** | [`MODULE_CATALOG.md`](MODULE_CATALOG.md), [`ALGORITHMS.md`](ALGORITHMS.md) | [`DATA_STRUCTURES_AND_INTERFACES.md`](DATA_STRUCTURES_AND_INTERFACES.md) | `source code/GlueApplyDesktop/modules/cad_engine/src/step_reader.cpp`, `view_projector.cpp` |
| **Modify G-Code Generation or Valve Timing** | [`PIPELINES.md`](PIPELINES.md), [`CONFIGURATION_REFERENCE.md`](CONFIGURATION_REFERENCE.md) | [`CHANGE_IMPACT_MAP.md`](CHANGE_IMPACT_MAP.md) | `source code/GlueApplyDesktop/modules/motion_dispatcher/src/gcode_generator.cpp` |
| **Debug Build Failures or Toolchains** | [`BUILD_RUN_DEBUG.md`](BUILD_RUN_DEBUG.md), [`DEPENDENCIES.md`](DEPENDENCIES.md) | [`CONFIGURATION_REFERENCE.md`](CONFIGURATION_REFERENCE.md) | `source code/GlueApplyDesktop/CMakeLists.txt`, `source code/Marlin-2.1.2.5/platformio.ini` |
| **Tweak Machine Hardware, Pins, or UART** | [`HARDWARE_AND_PROTOCOLS.md`](HARDWARE_AND_PROTOCOLS.md) | [`CONFIGURATION_REFERENCE.md`](CONFIGURATION_REFERENCE.md) | `source code/Marlin-2.1.2.5/Marlin/Configuration.h`, `source code/Marlin-2.1.2.5/GcodeExecute.cpp` |
| **Optimize System Performance / Latency** | [`PERFORMANCE_ANALYSIS.md`](PERFORMANCE_ANALYSIS.md), [`ALGORITHMS.md`](ALGORITHMS.md) | [`DATA_FLOW.md`](DATA_FLOW.md) | `source code/GlueApplyDesktop/modules/matcher_engine/src/shape_matcher.cpp` |
| **Assess Regression Risks Before Merging** | [`CHANGE_IMPACT_MAP.md`](CHANGE_IMPACT_MAP.md), [`TESTING_AND_VALIDATION.md`](TESTING_AND_VALIDATION.md) | [`BUGS_RISKS_AND_TECHNICAL_DEBT.md`](BUGS_RISKS_AND_TECHNICAL_DEBT.md) | `source code/GlueApplyDesktop/tests/` |

---

## 6. Pre-Modification Rules for AI Agents

Before applying any code changes to this repository, verify the following:
1. **Never alter verified math invariants**: The 4-frame coordinate transformation pipeline and $\Delta L$ shutoff formulation have zero tolerance for unverified modifications.
2. **Never bypass `TiltRejector`**: The motion gate unconditionally halts G-code dispatch if `score < 0.82` or part boundary is violated (`MatchRejectedError`). Do not catch and suppress this exception.
3. **Preserve `M302 S0` in serial communications**: MKS Gen L firmware runs Marlin with cold extrusion prevention enabled (`EXTRUDE_MINTEMP 170`). Any communication tool must send `M302 S0` upon connection.
4. **Execute regression tests immediately**: Run `glue_tests.exe` (31 tests) whenever touching any files in `source code/GlueApplyDesktop`.
