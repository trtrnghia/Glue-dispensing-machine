# Project Overview — GLUE01 Automatic Vision-Guided Dispenser

> **Document Status:** Complete & Cross-Verified  
> **Primary References:** `generate_datn_docx.py`, `GlueApplyDesktop/README.md`, `testhalcon/test.py`, `Cad/Electrical cabinet/build_enclosure.py`

---

## 1. Problem Statement & Industrial Motivation

In modern precision electronics, automotive, and medical device manufacturing (e.g., smartphone casing water-resistant sealing, PCB conformal coating, automotive ECU gaskets), fluid dispensing is a mission-critical assembly phase. 

Traditional industrial dispensing systems suffer from three severe bottlenecks:
1. **Reliance on Mechanical Jigs / Fixtures (Đồ gá cơ khí):** Workpieces must be clamped mechanically into rigid fixtures to guarantee positioning under the needle. Changing product models requires 2 to 4 hours of fixture replacement and re-alignment, incurring fixture costs of \$200 - \$1,000 per SKU.
2. **Conveyor Stop-and-Go Stutter:** Conventional gantries require the conveyor belt to halt completely while the needle dispenses, drastically throttling assembly line throughput.
3. **Fluid Pooling & Endpoint Blobs:** Due to viscoelastic fluid properties and pneumatic line compliance, shutting off a valve at the geometric end of a toolpath causes excessive fluid pooling, leading to defective seal profiles.

### The GLUE01 Solution
The **GLUE01** system achieves **fully autonomous, jig-free, on-the-fly dispensing** on a continuously moving conveyor belt (~163.4 mm/s). The system pairs CAD-driven digital twins with multi-scale machine vision to detect random workpiece positions and rotations, predicts conveyor motion drift, and dynamically guides a high-speed Cartesian XY gantry (up to 1,000 mm/s rapid traverse, 373 mm/s dispensing speed) while executing precision early valve shutoff compensation ($\Delta L$).

---

## 2. System Scope & Technical Boundaries

```
[CAD Design / STEP AP214/242]
       │
       ▼
[GlueApplyDesktop (C++20 / Qt6 / OCCT)]
       ├── 3D B-Rep Centroid Rotation & Planar Face Selection
       ├── Spatial Edge Filtering (+/-0.05 mm) & Continuous Path Chaining
       ├── HLR Silhouette Extraction & Anti-Aliased Raster Rendering
       ├── 3-Level Gaussian Pyramid Feature Extraction
       └── Self-Contained Job Package Export (.json, .dxf, .png)
       │
       ▼
[Execution & Real-Time Tracking]
       ├── Machine Camera Capture (1080p @ 30 FPS, scale 0.771 px/mm)
       ├── Sub-Pixel Directional Gradient Matching (Score >= 0.82)
       ├── Multi-Object Tracking & Conveyor Drift Compensation (4.2 px/frame)
       ├── Single-Nozzle FSM Scheduler (Right-to-Left Priority)
       └── Planar Hand-Eye Homography (H_cam_robot)
       │
       ▼
[Motion Controller & Actuators]
       ├── RS-274 G-Code Streaming (Win32 UART 250000 bps) OR Zero G-code 36B Binary (1000 Hz)
       ├── MKS Gen L V1.0 (ATmega2560 MCU running Marlin 2.1.2.5)
       ├── NEMA 23 57HS22 Stepper Motors + Leadshine DM542 Drivers
       └── Pneumatic Diaphragm Valve (18ms open delay, 22ms close delay)
```

---

## 3. High-Level Requirements vs Verified Behaviors

| Requirement Area | Documented Specification | Code-Verified Actual Behavior | Status |
| :--- | :--- | :--- | :--- |
| **CAD Ingestion** | STEP AP214 / AP242 solid models | Full B-Rep topology validation via OpenCASCADE `STEPControl_Reader`. Handles solids and compound shapes. | `VERIFIED_RUNTIME` |
| **Body Centroid Rotation** | Reorient part in 3D around body centroid | `StepReader::rotate_around_body_center` computes volume/surface centroid via `BRepGProp` and applies rigid `gp_Trsf`. | `VERIFIED_RUNTIME` |
| **Toolpath Extraction** | In-plane edge extraction | `SpatialFilter` checks edge vertices/samples against planar working face within $\pm 0.05$ mm; `DispenseGeometryExtractor` chains segments greedily. | `VERIFIED_RUNTIME` |
| **Vision Template Training** | HALCON-equivalent edge templates | `RasterGenerator` renders anti-aliased image with Gaussian blur ($\sigma=0.8$); `TemplateTrainer` extracts 3-level pyramid with normalized Sobel unit vectors $(n_x, n_y)$. | `VERIFIED_RUNTIME` |
| **Part Localization** | Sub-pixel pose estimation $[0, 360^\circ)$ | `ShapeMatcher` evaluates normalized gradient dot products; performs parabolic peak interpolation; `test.py` validates $<0.2$ px accuracy. | `VERIFIED_RUNTIME` |
| **Safety Interlock** | Reject tilted or out-of-bound workpieces | `TiltRejector` enforces `score >= 0.82` and sensor border margins; triggers `MatchRejectedError` halting motion dispatch. | `VERIFIED_RUNTIME` |
| **Coordinate Transformation** | Direct mapping from CAD to Robot | 4-frame transformation (`CoordinateTransform`) and hand-eye planar homography ($H_{cam\_robot}$) mapping camera pixels to gantry mm. | `VERIFIED_RUNTIME` |
| **Early Valve Shutoff** | Eliminate pooling at path endpoints | `GcodeGenerator::emit_path_with_valve_compensation` splits path at $(L_{total} - \Delta L)$ and emits `M9` while traversing remaining $\Delta L$. | `VERIFIED_RUNTIME` |
| **Conveyor Speed Compensation**| Dispense on moving conveyor (~163 mm/s) | `test.py` tracker compensates $-4.2$ px/frame drift; nozzle vector is dynamically synthesized: $ec{v}_{nozzle} = ec{v}_{circle} + ec{v}_{conv}$. | `VERIFIED_RUNTIME` |
| **Motion Protocol** | RS-274 G-Code & Zero G-code binary | Dual implementations: `GcodeExecute.cpp` streams RS-274 over serial; `test.py` & thesis document 36-byte `RobotPoint` binary streaming at 1000 Hz. | `VERIFIED_STATIC` |

---

## 4. Key Engineering Constraints & Assumptions

1. **Planar Dispensing Surface:** The dispensing surface of the workpiece must be planar (`GeomAbs_Plane`) and parallel to the conveyor surface within $\pm 2.0^\circ$ tilt.
2. **Fixed Optical Distance:** Camera focal axis is perpendicular to conveyor plane, maintaining constant optical magnification ($0.771$ px/mm in conveyor benchmark, $5.0$ px/mm in desktop CAD template).
3. **Room-Temperature Fluid Extrusion:** Cold extrusion lockout in 3D printer firmware must be disabled (`M302 S0`) since room-temperature adhesive does not require hotend heating.
4. **Conveyor Linearity:** The conveyor moves along a uniform linear trajectory (principally along $-X$ axis) at approximately constant velocity.
