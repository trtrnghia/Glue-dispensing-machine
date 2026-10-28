# System Architecture & Module Design

## 1. Overview

The **3D STEP Dispensing Viewer & Vision-Guided Dispenser** desktop application bridges 3D CAD design (STEP AP214/AP242) and precision robotic fluid dispensing. The system automates toolpath planning, body orientation manipulation around centroid, computer vision template training, real-time part localization, and RS-274 G-code synthesis.

```mermaid
flowchart TD
    subgraph Offline_Desktop_Mode ["Offline / Desktop Mode"]
        STEP["STEP CAD Model (.step)"] --> Reader["StepReader (OCCT)"]
        Reader --> BodyRot["Body Center Rotation (Quay quanh tâm body)"]
        BodyRot --> Picker["FacePicker (Planar Extraction)"]
        Picker --> Filter["SpatialFilter (Tolerance Checking)"]
        Filter --> Extractor["DispenseGeometryExtractor (Path Chaining)"]
        Picker --> HLR["HlrProjector (Hidden Line Removal)"]
        HLR --> Raster["RasterGenerator (Synthetic Image)"]
        Raster --> Trainer["TemplateTrainer (Gradient Pyramid)"]
        Extractor --> Package["JobPackage Export"]
        Trainer --> Package
    end

    subgraph Online_Machine_Mode ["Online / Machine Mode"]
        Camera["Camera Capture (Live/Simulated)"] --> Matcher["ShapeMatcher (Multi-Level Search)"]
        Package -.-> Matcher
        Matcher --> Rejector["TiltRejector (Score & Boundary Gate)"]
        Rejector -->|Valid Pose| Mapper["CoordinateMapper (Homography Transform)"]
        Rejector -->|Rejected| SafeStop["Emergency Interlock / Abort"]
        Package -.-> Mapper
        Mapper --> GcodeGen["GcodeGenerator (Early Shutoff Delta L)"]
        GcodeGen --> Machine["CNC / Robotic Dispenser Execution"]
    end
```

---

## 2. Module Decomposition

The codebase is organized into five decoupled C++20 libraries and one Qt6 desktop application:

```
GlueApplyDesktop/
├── modules/
│   ├── shared_types/       # Data contracts, geometric primitives, JSON serialization
│   ├── cad_engine/         # OCCT STEP import, body rotation, topology extraction, HLR
│   ├── vision_generator/   # Anti-aliased rasterization, hierarchical template training
│   ├── matcher_engine/     # Coarse-to-fine shape matching, tilt/safety rejection
│   └── motion_dispatcher/  # Coordinate mapping, G-code synthesis with valve timing
├── app/                    # Qt6 GUI, native OCCT 3D OpenGL viewport, HUD overlays
├── tests/                  # GoogleTest unit & end-to-end integration test suite
├── examples/               # Standalone runner & sample pipeline outputs
└── resources/              # Production STEP test models
```

### 2.1 `shared_types`
* **Responsibilities**: Canonical data contracts between all layers without propagating heavy third-party headers (OpenCASCADE/OpenCV) everywhere.
* **Core Types**:
  - `Point2D`, `Point3D`, `Vector3D`, `Segment2D`, `ProjectedSegment`
  - `WorkingFace`: Planar origin, normal, orthonormal reference axes ($X_{local}, Y_{local}$)
  - `DispensePath`: Segment list (lines, circular arcs, splines), cumulative distance, feed rate
  - `VisionTemplate`: Multi-resolution gradient features $(dx, dy, nx, ny, weight)$
  - `MatchResult`: Estimated pose $(u, v, \theta)$, similarity score $[0.0, 1.0]$, match time
  - `MotionConfig`: Workspace limits, feed rates, Z clearances, valve timings
  - `JobConfig`: Complete persistent JSON schema for jobs

### 2.2 `cad_engine`
* **Responsibilities**: CAD file ingestion, body centroid calculation, 3D body rotation around centroid, planar topology filtering, and projective 2D geometry generation.
* **Components**:
  - `StepReader`: Ingests AP214/AP242 files using OpenCASCADE `STEPControl_Reader`. Computes body centroid using volume/surface integrals (`BRepGProp`), applies rigid rotation around body center via `BRepBuilderAPI_Transform`, and maintains original shape backup.
  - `FacePicker`: Validates planarity (`GeomAbs_Plane`), derives outward normal, centroid, and in-plane orthonormal basis vectors.
  - `SpatialFilter`: Filters all model edges against the working plane within tolerance $\epsilon$ (default $\pm 0.05$ mm).
  - `DispenseGeometryExtractor`: Converts 3D edges into 2D in-plane curves, reconstructs arcs/lines, and chains collinear/continuous segments into ordered toolpaths.
  - `HlrProjector`: Utilizes `HLRBRep_Algo` to project complete solid geometry onto the camera optical plane, partitioning into visible, silhouette, and hidden lines.

### 2.3 `vision_generator`
* **Responsibilities**: Produces edge-contrast synthetic templates identical in appearance to actual camera captures.
* **Components**:
  - `RasterGenerator`: Maps projected segments to pixel coordinates with configurable scale (pixels/mm) and border margins. Renders anti-aliased geometry with Gaussian blur.
  - `TemplateTrainer`: Generates a Gaussian image pyramid (3 levels), extracts Sobel edge gradients, filters by magnitude, and normalizes orientation unit vectors.

### 2.4 `matcher_engine`
* **Responsibilities**: High-speed, rotation-invariant part localization and orientation estimation in camera frames.
* **Components**:
  - `ShapeMatcher`: Coarse-to-fine directional gradient matching across $360^\circ$ rotation space. Uses coarse pyramid level for candidate filtering followed by full-resolution sub-pixel refinement.
  - `TiltRejector`: Evaluates score thresholds ($\ge 0.82$) and boundary checks. Detects out-of-plane tilting, severe occlusion, or incorrect parts, immediately activating the safety interlock.

### 2.5 `motion_dispatcher`
* **Responsibilities**: Robot kinematic translation and executable machine program synthesis.
* **Components**:
  - `CoordinateMapper`: Translates toolpath points across CAD local mm $\to$ Template pixels $\to$ Camera pixels $\to$ Robot machine mm via camera homography matrix $H_{cam\_robot}$.
  - `GcodeGenerator`: Synthesizes RS-274 G-code with early valve shutoff ($\Delta L$) to eliminate tailing/blobs, applies rapid/dispense feed rates, and checks workspace boundary safety.

---

## 3. Data Flow & Concurrency

1. **Offline Mode**:
   - Operator imports STEP $\to$ optional body rotation around centroid $\to$ selects working face $\to$ `SpatialFilter` extracts toolpaths $\to$ `HlrProjector` produces silhouettes $\to$ `RasterGenerator` renders template $\to$ `TemplateTrainer` creates feature pyramid $\to$ `JobPackage` exports bundled archive.
2. **Online Mode**:
   - Machine camera grabs workpiece image $\to$ `ShapeMatcher` runs coarse-to-fine alignment $\to$ `TiltRejector` validates pose integrity $\to$ `CoordinateMapper` applies $H_{cam\_robot} \cdot R(\theta) \cdot \mathbf{x}_{cad} + \mathbf{t}$ $\to$ `GcodeGenerator` outputs validated G-code to machine controller.

---

## 4. Error Handling & Safety Interlocks

- Custom exception hierarchy derived from `std::runtime_error`:
  - `StepLoadError`: File corrupt or zero valid solids found.
  - `FacePickerError`: Selected face non-planar or invalid normal.
  - `MatchRejectedError`: Workpiece match score below safety threshold or outside camera field.
  - `WorkspaceViolationError`: Any toolpath point outside physical machine limits $[X_{min}, X_{max}]$, $[Y_{min}, Y_{max}]$, $[Z_{min}, Z_{max}]$.
  - `InvalidMotionConfigError`: Ill-conditioned feed rate or $Z_{work} \ge Z_{safe}$.
- **Zero-Tolerance Motion Gate**: The motion dispatcher will unconditionally refuse to emit G-code or signal the robot controller if `MatchResult::valid == false` or `score < threshold`.
