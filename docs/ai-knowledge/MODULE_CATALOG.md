# Module Catalog — Subsystems, Classes & Interfaces

> **Document Status:** Complete & Cross-Verified  
> **Primary Sources:** `GlueApplyDesktop/modules/`, `GlueApplyDesktop/app/`, `testhalcon/test.py`, `Marlin-2.1.2.5/GcodeExecute.cpp`

---

## 1. Subsystem Catalog Summary

| Subsystem Name | Root Directory | Language | Primary Responsibilities |
| :--- | :--- | :--- | :--- |
| `cad_engine` | `GlueApplyDesktop/modules/cad_engine` | C++20 / OCCT 7.9.3 | STEP ingestion, body centroid rotation, face picking, edge spatial filtering, HLR, DXF export |
| `vision_generator`| `GlueApplyDesktop/modules/vision_generator` | C++20 / OpenCV 4.13.0 | CAD rasterization, Gaussian pyramid generation, normalized gradient feature extraction |
| `matcher_engine` | `GlueApplyDesktop/modules/matcher_engine` | C++20 / OpenCV 4.13.0 | Coarse-to-fine rotation-invariant template matching, tilt & boundary safety rejection |
| `motion_dispatcher`| `GlueApplyDesktop/modules/motion_dispatcher`| C++20 | Coordinate frame mapping (Homography $H$), RS-274 G-code synthesis with early valve shutoff ($\Delta L$) |
| `shared_types` | `GlueApplyDesktop/modules/shared_types` | C++20 / nlohmann_json | Geometric primitives, configuration data contracts, JSON serialization, coordinate transformations |
| `desktop_app` | `GlueApplyDesktop/app` | C++20 / Qt6.11 | UI widgets, native OCCT 3D OpenGL viewport, HUD overlays, sidebar panels, event coordination |
| `conveyor_sim` | `testhalcon/test.py` | Python 3 / OpenCV / NumPy | Real-time 30 FPS conveyor simulation, subpixel matching, multi-object tracking, FSM single-nozzle motion |
| `serial_streamer`| `Marlin-2.1.2.5/GcodeExecute.cpp` | C++ (Win32 API) | Ultra-low latency USB serial streaming controller for MKS Gen L (250000 bps) |

---

## 2. Detailed Component Catalog

### 2.1 Subsystem: `cad_engine`

#### `StepReader`
- **Location:** `modules/cad_engine/include/cad_engine/step_reader.hpp`, `src/step_reader.cpp:28-213`
- **Role:** STEP AP214/AP242 file loading, entity mapping, bounding box calculation, volumetric centroid evaluation, and rigid body rotation around centroid.
- **Key Methods:**
  - `bool load_file(const std::string& filepath)`: Parses STEP file via `STEPControl_Reader`.
  - `Point3D compute_body_center() const`: Computes center of mass via `BRepGProp::VolumeProperties` / `SurfaceProperties`.
  - `void rotate_around_body_center(double ax_deg, double ay_deg, double az_deg)`: Multiplies Euler rotation transforms around `body_center` via `BRepBuilderAPI_Transform`.
  - `void reset_orientation()`: Restores original unrotated B-Rep shape.
  - `TopoDS_Face get_face(size_t index) const`: Retrieves face by 0-indexed entity index.
- **Verification Status:** `VERIFIED_RUNTIME` (Covered by 6 unit tests in `test_cad_engine.cpp`).

#### `FacePicker`
- **Location:** `modules/cad_engine/include/cad_engine/face_picker.hpp`, `src/face_picker.cpp:16-80`
- **Role:** Verifies planarity of selected faces and constructs an orthonormal local reference frame.
- **Key Methods:**
  - `bool is_planar(const TopoDS_Face& face) const`: Checks `BRepAdaptor_Surface::GetType() == GeomAbs_Plane`.
  - `WorkingFace extract_working_face(const TopoDS_Face& face, int face_id) const`: Calculates center, outward unit normal vector, and deterministic in-plane orthogonal axes ($\hat{\mathbf{x}}_{local}, \hat{\mathbf{y}}_{local}$).
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `SpatialFilter`
- **Location:** `modules/cad_engine/include/cad_engine/spatial_filter.hpp`, `src/spatial_filter.cpp:16-125`
- **Role:** Filters all CAD model edges against the working plane within user tolerance ($\epsilon = \pm 0.05$ mm).
- **Key Methods:**
  - `std::vector<TopoDS_Edge> filter_edges(const std::vector<TopoDS_Edge>& edges, const WorkingFace& working_face, SpatialFilterDiagnostics& out_diag) const`:
    - Fast path for straight lines: checks endpoints `d1, d2 <= tolerance`.
    - 5-point uniform parametric sampling for curved edges (0%, 25%, 50%, 75%, 100%).
    - Populates diagnostics: `accepted_edges_count`, `rejected_above_count`, `rejected_below_count`, `rejected_skewed_count`.
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `DispenseGeometryExtractor`
- **Location:** `modules/cad_engine/include/cad_engine/dispense_geometry_extractor.hpp`, `src/dispense_geometry_extractor.cpp:12-175`
- **Role:** Extracts 2D in-plane curves from 3D edges and chains connected segments into continuous toolpaths.
- **Key Methods:**
  - `DispenseSegment extract_edge(const TopoDS_Edge& edge, const WorkingFace& working_face) const`: Samples edge into `Point3D` vertices and in-plane `Point2D` local vertices.
  - `std::vector<DispensePath> chain_segments(const std::vector<DispenseSegment>& segments) const`: Greedy nearest-endpoint segment chaining with automatic direction reversal (`std::swap(start, end)`).
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `HlrProjector`
- **Location:** `modules/cad_engine/include/cad_engine/hlr_projector.hpp`, `src/hlr_projector.cpp:18-125`
- **Role:** Projects 3D CAD solids onto the optical camera plane using Hidden Line Removal algorithms.
- **Key Methods:**
  - `HlrResult project(const TopoDS_Shape& shape, const WorkingFace& working_face) const`: Configures `HLRAlgo_Projector` aligned with face normal and extracts visible silhouette outlines.
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `ViewProjector`
- **Location:** `modules/cad_engine/include/cad_engine/view_projector.hpp`, `src/view_projector.cpp:26-424`
- **Role:** Projects 3D sketches and body edges onto standard orthographic views (`Top`, `Bottom`, `Front`, `Back`, `Left`, `Right`).
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `DxfExporter`
- **Location:** `modules/cad_engine/include/cad_engine/dxf_exporter.hpp`, `src/dxf_exporter.cpp:110-392`
- **Role:** Synthesizes standard DXF files formatted specifically for HALCON XLD reader (`read_contour_xld_dxf`).
- **Layers Exported:** `CAD_CONTOURS` (part boundary) and `GLUE_TRAJECTORY` (dispensing paths). Generates companion HDevelop validation script (`.hdev`) and markdown guide.
- **Verification Status:** `VERIFIED_RUNTIME`.

---

### 2.2 Subsystem: `vision_generator`

#### `RasterGenerator`
- **Location:** `modules/vision_generator/include/vision_generator/raster_generator.hpp`, `src/raster_generator.cpp:106-373`
- **Role:** Renders synthetic edge-contrast templates from 2D CAD contours.
- **Key Methods:**
  - `VisionTemplate generate_raster(const std::vector<ProjectedSegment>& segments, const VisionConfig& config) const`: Computes pixel dimensions $W, H$ from CAD bounding box, resolution $k$ (px/mm), and padding $p$. Renders anti-aliased wireframe (`cv::LINE_AA`) and applies Gaussian blur ($\sigma = 0.8$).
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `TemplateTrainer`
- **Location:** `modules/vision_generator/include/vision_generator/template_trainer.hpp`, `src/template_trainer.cpp:9-116`
- **Role:** Extracts hierarchical multi-level normalized gradient features.
- **Key Methods:**
  - `bool train(VisionTemplate& tpl) const`: Builds 3-level Gaussian image pyramid via `cv::pyrDown`.
  - `TemplatePyramidLevel extract_level_features(const cv::Mat& img, int level, double scale, double center_u, double center_v) const`: Computes horizontal ($G_x$) and vertical ($G_y$) Sobel gradients, filters by magnitude threshold ($M > 30.0$), and stores unit vectors $n_x = G_x / M$, $n_y = G_y / M$.
- **Verification Status:** `VERIFIED_RUNTIME`.

---

### 2.3 Subsystem: `matcher_engine`

#### `ShapeMatcher`
- **Location:** `modules/matcher_engine/include/matcher_engine/shape_matcher.hpp`, `src/shape_matcher.cpp:12-283`
- **Role:** High-speed coarse-to-fine rotation-invariant directional gradient template matching.
- **Key Methods:**
  - `PreprocessedImage preprocess(const cv::Mat& img) const`: Computes Sobel gradients and normalized unit direction maps ($n_x, n_y$).
  - `double evaluate_pose(...)`: Computes dot product similarity score: $S = rac{1}{|\mathcal{F}|} \sum \max(0, \mathbf{n}_{target} \cdot \mathbf{n}_{tpl})$.
  - `MatchResult match(const cv::Mat& target_image, const VisionTemplate& tpl) const`:
    - Coarse search on Level 2 with coarse angle steps ($3.0^\circ$) across $[0^\circ, 360^\circ)$.
    - Fine search on Level 0 around candidates with fine angle steps ($0.5^\circ$).
    - Parabolic sub-pixel peak interpolation refinement.
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `TiltRejector`
- **Location:** `modules/matcher_engine/include/matcher_engine/tilt_rejector.hpp`, `src/tilt_rejector.cpp:8-70`
- **Role:** Hardware safety interlock gate preventing collisions or bad dispensing.
- **Key Methods:**
  - `MatchSafetyStatus classify(const MatchResult& result, int width, int height) const`: Enforces score threshold ($\ge 0.82$) and sensor margin ($\ge 5$ px).
  - `bool evaluate(...)`: Logs status and sets `result.valid = false` on violation.
- **Verification Status:** `VERIFIED_RUNTIME`.

---

### 2.4 Subsystem: `motion_dispatcher`

#### `CoordinateMapper`
- **Location:** `modules/motion_dispatcher/include/motion_dispatcher/coordinate_mapper.hpp`, `src/coordinate_mapper.cpp:8-86`
- **Role:** Transforms toolpath coordinates between CAD local mm and machine gantry mm via planar Homography $H_{cam\_robot}$.
- **Verification Status:** `VERIFIED_RUNTIME`.

#### `GcodeGenerator`
- **Location:** `modules/motion_dispatcher/include/motion_dispatcher/gcode_generator.hpp`, `src/gcode_generator.cpp:10-194`
- **Role:** Synthesizes RS-274 standard G-code with Early Valve Shutoff ($\Delta L$) pressure bleed compensation and workspace boundary validation.
- **Verification Status:** `VERIFIED_RUNTIME`.
