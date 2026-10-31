# System Pipelines — End-to-End Workflows — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `generate_diagrams.py`, `testhalcon/test.py`, `GlueApplyDesktop/modules/`

---

## 1. Inventory of System Pipelines

The system executes 7 distinct end-to-end data processing pipelines:
1. **Pipeline 1**: STEP CAD Ingestion & 3D Centroid Reorientation
2. **Pipeline 2**: Working Face Planar Isolation & Spatial Edge Filtering
3. **Pipeline 3**: Continuous Toolpath Chaining & Arc Fitting
4. **Pipeline 4**: Hidden Line Removal (HLR) & Synthetic Template Pyramid Training
5. **Pipeline 5**: Real-Time Multi-Scale Directional Gradient Matching
6. **Pipeline 6**: Multi-Object Conveyor Tracking & Drift Compensation
7. **Pipeline 7**: Single-Nozzle FSM Kinematic Planning & Early Valve Shutoff G-Code Generation

---

## 2. Pipeline 1: STEP CAD Ingestion & 3D Centroid Reorientation

- **Trigger**: Operator opens STEP file via GUI menu (`MainWindow::onOpenStep`) or CLI argument.
- **Entry Point**: `StepReader::load_file(filepath)` in `modules/cad_engine/src/step_reader.cpp:28`.
- **Processing Steps**:
  1. `STEPControl_Reader::ReadFile(filepath.c_str())`: Validates STEP syntax (AP214/AP242).
  2. `STEPControl_Reader::TransferRoots()`: Translates external representation into native OpenCASCADE `TopoDS_Shape`.
  3. `StepReader::extract_entities()`: Maps all solids, faces, and edges via `TopExp::MapShapes`.
  4. `StepReader::compute_body_center()`:
     - Calculates volume properties via `BRepGProp::VolumeProperties(shape, vol_props)`.
     - If solid volume $> 10^{-4}$, takes `vol_props.CentreOfMass()`.
     - Else executes fallback `BRepGProp::SurfaceProperties()`.
     - Else falls back to bounding box center $(x_{min} + x_{max})/2, (y_{min} + y_{max})/2, (z_{min} + z_{max})/2$.
  5. `StepReader::rotate_around_body_center(ax, ay, az)`:
     - Constructs translation to origin: $T(-C_{body})$.
     - Multiplies rotation matrix around $X, Y, Z$: $R_z \cdot R_y \cdot R_x$.
     - Constructs translation back: $T(C_{body})$.
     - Applies transform via `BRepBuilderAPI_Transform(shape, total_trsf, Standard_True)`.
- **Output**: Transformed `TopoDS_Shape` with recomputed bounding box and preserved topology.

---

## 3. Pipeline 2: Working Face Planar Isolation & Spatial Edge Filtering

- **Trigger**: Operator picks a 3D planar face or selects an orthographic view (`StdView::Top`, etc.).
- **Entry Point**: `FacePicker::extract_working_face()` and `SpatialFilter::filter_edges()`.
- **Processing Steps**:
  1. Planarity Validation: `BRepAdaptor_Surface::GetType() == GeomAbs_Plane`. If non-planar, throws `NonPlanarFaceError`.
  2. Local Frame Derivation: Normal vector $\hat{\mathbf{n}}$, centroid $C_{face}$, longest edge in-plane axis $\hat{\mathbf{x}}_{local}$, orthogonal axis $\hat{\mathbf{y}}_{local} = \hat{\mathbf{n}} 	imes \hat{\mathbf{x}}_{local}$.
  3. Spatial Tolerance Check (`SpatialFilter::filter_edges`):
     - Iterates through all model edges.
     - Straight lines: computes perpendicular distance $d = (\mathbf{P} - C_{face}) \cdot \hat{\mathbf{n}}$ for start and end vertices. If $|d_1| \le \epsilon$ and $|d_2| \le \epsilon$ ($\epsilon = 0.05$ mm), accepts edge.
     - Curves: Uniformly evaluates 5 points (0%, 25%, 50%, 75%, 100%). If all 5 points satisfy $|d| \le \epsilon$, accepts edge.
     - Categorizes rejected edges into `rejected_above`, `rejected_below`, or `rejected_skewed`.
- **Output**: Sub-collection of `TopoDS_Edge` strictly lying within the dispensing tolerance plane.

---

## 4. Pipeline 3: Continuous Toolpath Chaining & Arc Fitting

- **Trigger**: Output of `SpatialFilter` fed into path generator.
- **Entry Point**: `DispenseGeometryExtractor::extract_paths()` in `dispense_geometry_extractor.cpp:78`.
- **Processing Steps**:
  1. Edge Discretization: `extract_edge()` converts `TopoDS_Edge` into `DispenseSegment` (sampling 24-48 points for splines/curves, 2 endpoints for lines).
  2. Greedy Endpoint Chaining (`chain_segments()`):
     - Starts path with unvisited segment $S_0$, sets `current_end = S_0.end`.
     - Searches all remaining unvisited segments for closest start or end point within `connection_tolerance_mm` (default $0.5$ mm).
     - If connected via start point, appends directly.
     - If connected via end point, reverses segment (`std::swap(start, end)` and `std::reverse(samples)`).
     - Repeats until no connected segment exists, then closes or finishes path.
  3. Analytical Metric Fitting (`GluePath::compute_metrics()` in `glue_path.hpp:46`):
     - Shoelace formula computes closed polygon area $A = rac{1}{2} \sum (x_i y_{i+1} - x_{i+1} y_i)$.
     - Centroid: $C = (rac{1}{6A} \sum (x_i + x_{i+1}) c_i, rac{1}{6A} \sum (y_i + y_{i+1}) c_i)$.
     - Winding: $A > 0 \implies 	ext{CCW}$, $A < 0 \implies 	ext{CW}$.
     - Second moment tensor yields principal angle $	heta = rac{1}{2} 	ext{atan2}(2 S_{xy}, S_{xx} - S_{yy})$.
- **Output**: Array of ordered, continuous `DispensePath` structures.

---

## 5. Pipeline 4: HLR Projection & Synthetic Template Pyramid Training

- **Trigger**: Selection of working face.
- **Entry Point**: `HlrProjector::project()` and `TemplateTrainer::train()`.
- **Processing Steps**:
  1. `HLRBRep_Algo`: Injects solid shape, configures orthographic camera along face normal $\hat{\mathbf{n}}$, extracts visible outlines and silhouette edges.
  2. `RasterGenerator::generate_raster()`:
     - Computes bounding box $[x_{min}, x_{max}] 	imes [y_{min}, y_{max}]$ in local mm.
     - Renders lines with anti-aliasing `cv::LINE_AA` at resolution $k = 5.0$ px/mm with $p = 40$ px margin.
     - Convolves with Gaussian blur ($\sigma = 0.8$) to simulate camera point spread function (PSF).
  3. `TemplateTrainer::train()`:
     - Generates 3-level Gaussian image pyramid via `cv::pyrDown`: $L_0$ ($1	imes$), $L_1$ ($0.5	imes$), $L_2$ ($0.25	imes$).
     - Computes Sobel derivatives $G_x, G_y$ and gradient magnitude $M = \sqrt{G_x^2 + G_y^2}$.
     - Thresholds $M > 30.0$, extracts unit gradient directions $n_x = G_x / M$, $n_y = G_y / M$.
     - Stores relative pixel offsets $\Delta u = u - u_{ref}$, $\Delta v = v - v_{ref}$.
- **Output**: `VisionTemplate` containing 3 pyramid levels with up to 150 normalized gradient features per level.

---

## 6. Pipeline 5: Real-Time Multi-Scale Directional Gradient Matching

- **Trigger**: Incoming video frame or camera capture.
- **Entry Point**: `ShapeMatcher::match()` in `shape_matcher.cpp:121` and `test.py:181`.
- **Processing Steps**:
  1. Target Preprocessing: Converts target image to greyscale, downsamples $4	imes$ to coarse level, computes Sobel derivatives and unit gradients $(\mathbf{n}_{target, x}, \mathbf{n}_{target, y})$.
  2. Coarse Global Search:
     - Rotates template features in coarse angular increments ($\Delta 	heta = 3.0^\circ$) across full range $[0^\circ, 360^\circ)$.
     - Evaluates dot-product similarity: $S = rac{1}{N} \sum \max(0, \mathbf{n}_{target} \cdot \mathbf{n}_{tpl})$.
     - Retains candidate poses with $S \ge 0.50$.
  3. Fine Subpixel Refinement:
     - Evaluates around coarse candidates at full resolution (Level 0) with fine angular step ($0.5^\circ$) in window $\pm 3.0^\circ$.
     - Fits 1D quadratic polynomial through 3 adjacent discrete scores $(S_{-1}, S_0, S_{+1})$:
       $$\Delta x = rac{S_{-1} - S_{+1}}{2(S_{-1} - 2S_0 + S_{+1})}$$
     - Refines pose $(u, v, 	heta)$ to sub-pixel precision ($< 0.2$ px, $< 0.5^\circ$).
  4. Tilt & Safety Evaluation (`TiltRejector::evaluate`):
     - Validates $S \ge 0.82$ (safety score threshold).
     - Validates sensor margin ($u, v \ge 5$ px and $u \le W-5, v \le H-5$).
     - If violated, sets `valid = false` and raises `MatchRejectedError`.
- **Output**: Verified `MatchResult` with sub-pixel pose $(u, v, 	heta)$ and similarity score.

---

## 7. Pipeline 6: Multi-Object Conveyor Tracking & Drift Compensation

- **Trigger**: Periodic frame update in conveyor simulation (`testhalcon/test.py:560`).
- **Processing Steps**:
  1. Position Prediction: Advances all active workpieces by conveyor drift velocity: $pred\_x = cx - 4.2$ px.
  2. Bipartite Association Gate: Compares detected vision poses against predicted positions using Euclidean distance gate $R_{gate} = 45.0$ px:
     $$d = \sqrt{(col_i - pred\_x)^2 + (row_i - cy)^2} < 45.0$$
  3. State Update: Updates associated workpiece $(cx, cy, s, 	heta)$, resets `misses = 0`, sets `is_visible = True`.
  4. Workpiece Spawning: Detects new unassociated candidates entering camera FOV ($50 < col < 1870$), initializes `TrackedWorkpiece` with status `PENDING`.
  5. Boundary Purge: Workpieces drifting beyond boundary ($cx < 40$ px) or missing detection for $\ge 3$ consecutive frames are instantly purged, eliminating ghost traces.
- **Output**: Stable, persistent workpiece IDs and real-time conveyor coordinates.

---

## 8. Pipeline 7: Single-Nozzle FSM Planning & Early Valve Shutoff G-Code

- **Trigger**: Validated match and trajectory output.
- **Entry Point**: `GcodeGenerator::generate_gcode()` in `gcode_generator.cpp:62`.
- **Processing Steps**:
  1. Safety Boundary Check (`validate_safety`): Confirms all transformed toolpath points fall strictly inside $[X_{min}, X_{max}]$, $[Y_{min}, Y_{max}]$, $[Z_{min}, Z_{max}]$.
  2. Cumulative Arc-Length Calculation: Computes cumulative distance $d_i = \sum_{j=1}^i \|\mathbf{P}_j - \mathbf{P}_{j-1}\|$.
  3. Early Shutoff Split Point Calculation:
     $$L_{shutoff} = \max(0.0, L_{total} - \Delta L)$$
     where $\Delta L = 	ext{valve\_close\_advance\_mm}$ (default $1.5$ mm).
  4. Segment Traversal & G-Code Emission:
     - Rapid move to start: `G0 X.. Y.. F<rapid_feed>`
     - Plunge to working height: `G0 Z<z_work>`
     - Valve ON: `M8` followed by dwell `G4 P<valve_open_delay_ms>`
     - Emits `G1 X.. Y.. F<feed_rate>` along segments.
     - When $d_{prev} < L_{shutoff} \le d_{curr}$, interpolates exact split point $\mathbf{P}_{shutoff}$, emits `G1 X<shutoff> Y<shutoff>`, immediately emits `M9 ; Valve OFF (Early shutoff Delta L)`, and finishes segment motion to bleed pressure.
     - Valve close dwell: `G4 P<valve_close_delay_ms>` (suck-back stabilization).
     - Retract: `G0 Z<z_safe> F<rapid_feed>`.
- **Output**: RS-274 standard G-code file or 36-byte binary `RobotPoint` stream.
