# Performance Analysis, Benchmarks & Bottlenecks — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `test_end_to_end.cpp`, `generate_datn_docx.py` Ch. 4-5, `testhalcon/test.py`

---

## 1. Execution Latency Profiles

### 1.1 Offline CAD Ingestion & Job Package Generation
Measured on standard workstation hardware (Intel Core i7 / AMD Ryzen 7, Windows 11):

| Operation Phase | Target Subsystem | Typical Latency | Peak Memory | Performance Notes |
| :--- | :--- | :--- | :--- | :--- |
| **STEP File Ingestion** | `StepReader::load_file` | $120 - 280$ ms | $\sim 45$ MB | Scales with B-Rep face/edge count |
| **Centroid & Inertia Integration** | `StepReader::compute_body_center` | $15 - 35$ ms | $\sim 5$ MB | Fast numerical boundary integration |
| **Body Rigid Rotation** | `StepReader::rotate_around_body_center` | $25 - 60$ ms | $\sim 20$ MB | `BRepBuilderAPI_Transform` full rebuild |
| **Planar Spatial Edge Filtering** | `SpatialFilter::filter_edges` | $10 - 25$ ms | $< 2$ MB | $O(E)$ with 5-point parametric sampling |
| **HLR Silhouette Projection** | `HlrProjector::project` | $40 - 85$ ms | $\sim 35$ MB | OpenCASCADE hidden line algorithm |
| **Anti-Aliased Rasterization** | `RasterGenerator::generate_raster` | $8 - 15$ ms | $\sim 10$ MB | `cv::LINE_AA` + Gaussian blur ($\sigma=0.8$) |
| **3-Level Pyramid Training** | `TemplateTrainer::train` | $12 - 22$ ms | $\sim 8$ MB | Sobel gradients + unit vector normalization |
| **Job Package Archive Export** | `JobPackage::export_package` | $15 - 30$ ms | $< 5$ MB | JSON formatting & PNG disk write |

---

### 1.2 Real-Time Online Vision & Motion Loop
Target frame time budget at 30 FPS: **33.3 ms per frame**:

```
[Camera Capture & Transfer]:   ~4.0 ms
[Coarse Match Search (Level 2)]: ~12.5 ms
[Fine Match Subpixel Refine]:   ~6.5 ms
[Tilt & Safety Validation]:     ~0.2 ms
[Tracking & Drift Predictor]:   ~0.8 ms
[FSM Nozzle Update & HUD Draw]: ~3.5 ms
─────────────────────────────────────────────
Total Processing Duration:       ~27.5 ms (Well within 33.3 ms budget)
Operating Headroom:              ~17.4% CPU idle margin
```

---

## 2. Kinematic Velocity & Throughput Benchmarks

- **Rapid Traverse ($G0$)**: $1,000.0$ mm/s ($60,000$ mm/min).
- **Dispensing Extrusion ($G1$)**: $373.0$ mm/s ($22,380$ mm/min).
- **Conveyor Belt Linear Speed**: $163.4$ mm/s ($4.2$ px/frame at 30 FPS).
- **Dispensing Cycle per Part**:
  - Trajectory: Circular seal bead $R = 47.5$ mm (circumference $C = 2 \pi R \approx 298.45$ mm).
  - Traversal time at $373$ mm/s: $t = 298.45 / 373.0 \approx 0.80$ seconds ($24$ video frames).
  - Rapid repositioning: $\sim 0.25 - 0.45$ seconds.
  - Overall cycle time per part: $\approx 1.25$ seconds.
  - Steady-state output: **$\approx 2,880$ parts/hour**.

---

## 3. Computational Bottlenecks & Optimization Strategies

1. **Full-Angle Coarse Search Optimization**:
   - Evaluating all $360^\circ$ at $3.0^\circ$ coarse increments requires 120 rotations.
   - *Optimization Implemented*: In `test.py`, feature lookups are converted into vectorized slice views (`Point List Lookup Table`), eliminating nested coordinate loops. In `ShapeMatcher.cpp`, rotated feature offsets are pre-cached in `RotatedFeature` structs before iterating through pixels.
2. **Serial Parsing Bottleneck in RS-274 Mode**:
   - In standard RS-274 mode, parsing ASCII floats (`G1 X... Y...`) inside the 8-bit AVR MCU limits streaming frequency to $\sim 200$ Hz.
   - *Optimization Implemented*: High-frequency continuous toolpaths are packed into fixed 36-byte binary `RobotPoint` structures, enabling direct memory copies into the motion planner buffer at 1,000 Hz.
3. **Memory Footprint**:
   - The entire `GlueApplyDesktop` application occupies $< 250$ MB RAM even with complex CAD models and active OpenGL viewport buffers.
