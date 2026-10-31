# System Architecture & Subsystem Boundaries — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Primary References:** `GlueApplyDesktop/docs/architecture.md`, `generate_diagrams.py`, `generate_datn_docx.py`

---

## 1. Dual-Mode Operational Architecture

The GLUE01 architecture is organized into two distinct execution tiers:
1. **Tier 1: Offline Desktop CAD/CAM Mode (`GlueApplyDesktop`)**:  
   Interactive desktop environment running on an engineering workstation. Ingests 3D CAD designs (STEP), provides 3D OpenGL visualization with arbitrary body rotation around centroid, extracts planar working surfaces, generates continuous toolpaths, renders synthetic silhouette templates via Hidden Line Removal (HLR), extracts multi-scale normalized gradient features, and exports self-contained portable **Job Packages**.
2. **Tier 2: Online Machine Vision & Execution Mode (`testhalcon` / `GcodeExecute` / Marlin)**:  
   High-speed real-time execution environment deployed on the factory floor machine. A machine camera captures moving workpieces on the conveyor belt. The vision engine detects position and orientation in sub-pixel resolution, tracks workpieces while compensating for conveyor drift, coordinates a single dispensing nozzle via a Finite State Machine (FSM), and streams motion commands to the CNC gantry via RS-274 G-code or Zero G-code 36-byte binary packets.

```mermaid
flowchart TD
    subgraph TIER_1 ["TIER 1: OFFLINE DESKTOP CAD/CAM MODE (GlueApplyDesktop)"]
        direction TB
        STEP["3D STEP Model (.step)"] --> OCCT["StepReader (OpenCASCADE 7.9.3)"]
        OCCT --> ROT["Body Center Rotation (BRepGProp & gp_Trsf)"]
        ROT --> FACE["FacePicker (Planar Extraction)"]
        FACE --> SPATIAL["SpatialFilter (+/-0.05mm Tolerance)"]
        SPATIAL --> CHAIN["DispenseGeometryExtractor (Greedy Path Chaining)"]
        FACE --> HLR["HlrProjector (HLRBRep_Algo Silhouettes)"]
        HLR --> RASTER["RasterGenerator (Anti-aliased cv::LINE_AA)"]
        RASTER --> TRAIN["TemplateTrainer (3-Level Gaussian Pyramid)"]
        CHAIN --> PKG["Job Package Export (.json, .dxf, .png)"]
        TRAIN --> PKG
    end

    subgraph TIER_2 ["TIER 2: ONLINE MACHINE VISION & EXECUTION MODE"]
        direction TB
        CAM["Industrial Camera (1080p @ 30 FPS)"] --> MATCH["ShapeMatcher (Multi-Scale Gradient Search)"]
        PKG -.-> MATCH
        MATCH --> GATE{"TiltRejector Gate (Score >= 0.82)"}
        GATE -->|Pass| TRACK["Multi-Object Tracker (-4.2 px/frame drift)"]
        GATE -->|Reject| HALT["Emergency Interlock Halt"]
        TRACK --> FSM["Single Nozzle FSM Scheduler (Right-to-Left)"]
        FSM --> KINEMATICS["Kinematic Vector Sum: V_nozzle = V_circle + V_conv"]
        KINEMATICS --> STREAM["Motion Dispatch: RS-274 G-Code OR Zero G-code 36B Stream"]
        STREAM --> MCU["MKS Gen L (Marlin 2.1.2.5 MCU)"]
        MCU --> MOTORS["NEMA 23 Motors + DM542 Drivers"]
        MCU --> VALVE["Pneumatic Diaphragm Valve (Delta L Bleed)"]
    end
```

---

## 2. Decoupled Modular Library Design (`GlueApplyDesktop`)

The desktop application is built with modern C++20 and strict dependency isolation:

```mermaid
classDiagram
    class shared_types {
        +Point2D, Point3D, Vector3D
        +WorkingFace, DispensePath
        +VisionTemplate, TemplateFeature
        +MatchResult, MotionConfig, JobConfig
        +CoordinateTransform
    }
    class cad_engine {
        +StepReader
        +FacePicker
        +SpatialFilter
        +DispenseGeometryExtractor
        +HlrProjector
        +ViewProjector
        +DxfExporter
    }
    class vision_generator {
        +RasterGenerator
        +TemplateTrainer
    }
    class matcher_engine {
        +ShapeMatcher
        +TiltRejector
    }
    class motion_dispatcher {
        +CoordinateMapper
        +GcodeGenerator
    }

    cad_engine ..> shared_types : depends on
    vision_generator ..> shared_types : depends on
    matcher_engine ..> shared_types : depends on
    motion_dispatcher ..> shared_types : depends on
```

### 2.1 Dependency Isolation Principles
1. **Third-Party Header Containment**: Heavy third-party library headers (OpenCASCADE `gp_Pnt.hxx`, `TopoDS_Shape.hxx` or OpenCV `cv::Mat`) are encapsulated strictly within their respective modules. `shared_types` exposes lightweight, canonical standard types (`Point3D`, `Vector3D`, `Segment2D`) to prevent header pollution and long compilation cascades.
2. **Memory Safety**: Pass-by-const-reference for large geometries and `std::move` semantics for heap-allocated vectors and image buffers.
3. **No Dynamic Polymorphism Overhead**: The core mathematical and geometric conversion routines (`CoordinateTransform`, `SpatialFilter`, `GcodeGenerator`) use direct static dispatch and inline evaluation without virtual method overhead.

---

## 3. Communication Architecture: Dual Motion Protocols

The repository implements and contrasts two distinct motion communication paradigms:

### Paradigm A: Standard RS-274 ASCII G-Code Streaming (`GcodeExecute.cpp`)
- **Transport**: Win32 native Serial API (`CreateFileA`, `SetupComm`, `SetCommState`) over USB CDC COM port.
- **Baud Rate**: 250,000 baud, 8N1, DTR auto-reset enabled.
- **Protocol**: Ping-pong character stream (`G0`, `G1`, `M8`, `M9`, `G4`). Waits for `ok` acknowledgment from Marlin firmware.
- **Strengths**: Universal compatibility with open-source CNC/3D printer controllers; human-readable log stream.
- **Weaknesses**: ASCII string parsing overhead in MCU (`atof`/`sscanf`), bounded transmission frequency (100 - 250 Hz).

### Paradigm B: Zero G-code 36-Byte Binary Streaming (`generate_datn_docx.py` Ch. 4)
- **Transport**: Raw binary stream over high-speed USB CDC.
- **Update Frequency**: 1,000 Hz fixed-frequency update.
- **Packet Structure (`RobotPoint`)**: 36 bytes fixed layout:
  - `sequence_id` (uint64_t, 8B): Monotonic packet counter.
  - `x, y, z` (double, 24B): IEEE-754 64-bit target coordinates in machine mm.
  - `feed_rate` (double, 8B): Instantaneous speed in mm/min.
  - `type` (uint8_t, 1B): Motion type (Rapid, Dispense, Calibration).
  - `valve_state` (bool, 1B): Valve energization flag.
  - `dwell_ms` (uint16_t, 2B): Microsecond/millisecond dwell timing.
  - `crc16` (uint16_t, 2B): CRC-16-CCITT packet checksum.
- **Strengths**: Near-zero MCU parsing overhead (`memcpy` directly into ring buffer), zero jitter, microsecond-accurate valve synchronization.

---

## 4. Key Architectural Trade-Offs & Decisions

| Decision | Alternative Considered | Rationale & Code Evidence |
| :--- | :--- | :--- |
| **OpenCASCADE (OCCT) B-Rep CAD Engine** | Triangulated STL / Mesh representation | STL meshes lose true analytical geometry (cylinders become faceted polygons). B-Rep preserves exact curves (`GeomAbs_Circle`), allowing sub-micron toolpath reconstruction (`StepReader.cpp:76-115`). |
| **Direct Directional Gradient Matching** | Commercial HALCON runtime or normalized cross-correlation (NCC) | Eliminates expensive commercial license restrictions. Directional gradient dot-products ($S = rac{1}{N} \sum \mathbf{n}_{tgt} \cdot \mathbf{n}_{tpl}$) are contrast-invariant and robust to illumination changes (`shape_matcher.cpp:81-110`). |
| **Early Valve Shutoff ($\Delta L$)** | Instantaneous valve shutoff at path endpoint | Fluid line compliance and needle nozzle capillarity cause pooling. Shutting off valve $\Delta L$ mm prior to path end allows residual pressure to bleed off cleanly (`gcode_generator.cpp:148-176`). |
| **FSM Single-Nozzle Priority (Right-to-Left)** | Nearest-workpiece-first or FIFO | The conveyor moves right-to-left. Workpieces on the far right have maximum remaining transit time inside the robot's physical X workspace (`test.py:648-659`). |
