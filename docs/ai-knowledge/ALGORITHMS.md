# Algorithmic Foundations & Mathematical Derivations — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `modules/matcher_engine/src/shape_matcher.cpp`, `modules/cad_engine/src/`, `testhalcon/test.py`, `temp.py`

---

## 1. Inventory of Core Algorithms

| Algorithm ID | Algorithm Name | Source File & Lines | Mathematical Basis | Complexity |
| :--- | :--- | :--- | :--- | :--- |
| `ALG-01` | Volumetric Centroid Integration | `step_reader.cpp:139-159` | Gauss Divergence Theorem volume integrals | $O(F)$ faces |
| `ALG-02` | Planar Spatial Edge Filtering | `spatial_filter.cpp:16-100` | Point-to-plane orthogonal projection distance | $O(E)$ edges |
| `ALG-03` | Continuous Toolpath Chaining | `dispense_geometry_extractor.cpp:99-172` | Greedy nearest-neighbor endpoint graph traversal | $O(N^2)$ worst |
| `ALG-04` | Analytical Polyline Metrics | `glue_path.hpp:46-120` | Shoelace polygon area & second moment tensor | $O(P)$ points |
| `ALG-05` | Normalized Gradient Feature Extraction | `template_trainer.cpp:44-115` | Sobel convolution & vector normalization | $O(W 	imes H)$ |
| `ALG-06` | Multi-Level Shape Matching | `shape_matcher.cpp:121-283` | Coarse-to-fine directional gradient dot products | $O(K \cdot N_{cand} \cdot |\mathcal{F}|)$ |
| `ALG-07` | Parabolic Peak Subpixel Interpolation | `temp.py:1-48`, `shape_matcher.cpp:240-270` | 1D quadratic Taylor expansion extremum | $O(1)$ |
| `ALG-08` | Associative Conveyor Drift Tracking | `test.py:560-605` | Constant-velocity Kalman predictor with gating | $O(M 	imes N)$ |
| `ALG-09` | Early Valve Shutoff Compensation | `gcode_generator.cpp:148-176` | Linear arc-length interpolation along polyline | $O(P)$ points |
| `ALG-10` | Planar Hand-Eye Homography | `coordinate_transform.hpp:91-110` | Direct Linear Transformation (DLT) $3 	imes 3$ mapping | $O(1)$ |

---

## 2. Mathematical Formulations & Implementations

### ALG-01: Volumetric & Surface Centroid Evaluation
- **Problem**: Accurately find the 3D center of rotation of a complex CAD solid so that rotations do not produce translational eccentricity.
- **Mathematical Model**:
  Using OpenCASCADE's `BRepGProp::VolumeProperties`:
  $$V = \iiint_V dV = rac{1}{3} \iint_{\partial V} \mathbf{x} \cdot \hat{\mathbf{n}} \, dS$$
  $$\mathbf{C}_{body} = rac{1}{V} \iiint_V \mathbf{x} \, dV = rac{1}{2V} \iint_{\partial V} (\mathbf{x} \cdot \hat{\mathbf{n}}) \mathbf{x} \, dS$$
- **Implementation (`step_reader.cpp:142-159`)**:
  ```cpp
  GProp_GProps vol_props;
  BRepGProp::VolumeProperties(shape_, vol_props);
  if (vol_props.Mass() > 1e-4) {
      gp_Pnt p = vol_props.CentreOfMass();
      return Point3D(p.X(), p.Y(), p.Z());
  }
  // Fallback to surface integrals
  GProp_GProps surf_props;
  BRepGProp::SurfaceProperties(shape_, surf_props);
  if (surf_props.Mass() > 1e-4) {
      gp_Pnt p = surf_props.CentreOfMass();
      return Point3D(p.X(), p.Y(), p.Z());
  }
  ```

---

### ALG-02: Planar Spatial Edge Filtering
- **Problem**: Reject all internal ribs, vertical bosses, and chamfers that do not lie on the dispensing plane.
- **Mathematical Model**:
  Let the working plane be defined by origin $C_{face}$ and normal $\hat{\mathbf{n}}$.
  The perpendicular signed distance from any point $\mathbf{P} \in \mathbb{R}^3$ to the plane is:
  $$d(\mathbf{P}) = (\mathbf{P} - C_{face}) \cdot \hat{\mathbf{n}}$$
  An edge curve $\mathbf{C}(t), t \in [0, 1]$ is accepted if and only if:
  $$\max_{t \in [0, 1]} |d(\mathbf{C}(t))| \le \epsilon \quad (\epsilon = 0.05 	ext{ mm})$$
- **Implementation (`spatial_filter.cpp:35-80`)**:
  - For straight lines (`GeomAbs_Line`): checks endpoints $t = 0$ and $t = 1$.
  - For non-linear curves: uniformly evaluates 5 points $t \in \{0.0, 0.25, 0.50, 0.75, 1.0\}$.

---

### ALG-04: Analytical Polyline Metrics (Shoelace & Second Moments)
- **Problem**: Extract exact area, centroid, winding direction, and principal inertia orientation of toolpaths.
- **Mathematical Model (`glue_path.hpp:65-115`)**:
  For an $N$-vertex polyline $(x_i, y_i)$:
  1. **Signed Area**:
     $$A = rac{1}{2} \sum_{i=0}^{N-1} (x_i y_{i+1} - x_{i+1} y_i)$$
     $A > 0 \implies 	ext{CCW Winding}$; $A < 0 \implies 	ext{CW Winding}$.
  2. **Centroid**:
     $$C_x = rac{1}{6A} \sum_{i=0}^{N-1} (x_i + x_{i+1})(x_i y_{i+1} - x_{i+1} y_i)$$
     $$C_y = rac{1}{6A} \sum_{i=0}^{N-1} (y_i + y_{i+1})(x_i y_{i+1} - x_{i+1} y_i)$$
  3. **Principal Orientation ($	heta$)**:
     Central second moments of segments about $C$:
     $$S_{xx} = \sum \int (x - C_x)^2 ds, \quad S_{yy} = \sum \int (y - C_y)^2 ds, \quad S_{xy} = \sum \int (x - C_x)(y - C_y) ds$$
     $$	heta = rac{1}{2} \operatorname{atan2}(2 S_{xy}, S_{xx} - S_{yy}) \in [-90^\circ, +90^\circ)$$

---

### ALG-06: Directional Gradient Shape Matching
- **Problem**: Find the rotation $[0, 360^\circ)$ and position $(u, v)$ of a workpiece under illumination variations without proprietary software.
- **Mathematical Model**:
  At each edge feature $i \in \mathcal{F}$, the template specifies an offset $(\Delta u_i, \Delta v_i)$ and normalized unit direction vector $\mathbf{n}_{tpl, i} = (n_{x,i}, n_{y,i})$.
  When rotated by angle $	heta$:
  $$\mathbf{n}_{tpl, i}^	heta = egin{bmatrix} \cos	heta & -\sin	heta \ \sin	heta & \cos	heta \end{bmatrix} egin{bmatrix} n_{x,i} \ n_{y,i} \end{bmatrix}, \quad \Delta \mathbf{p}_i^	heta = egin{bmatrix} \cos	heta & -\sin	heta \ \sin	heta & \cos	heta \end{bmatrix} egin{bmatrix} \Delta u_i \ \Delta v_i \end{bmatrix}$$
  The similarity score $S$ at candidate pose $(u, v, 	heta)$ is the average dot product with target image unit gradient $\mathbf{n}_{target}$:
  $$S(u, v, 	heta) = rac{1}{|\mathcal{F}|} \sum_{i=1}^{|\mathcal{F}|} \max\left(0, \, \mathbf{n}_{target}(u + \Delta u_i^	heta, \, v + \Delta v_i^	heta) \cdot \mathbf{n}_{tpl, i}^	hetaight)$$
  Scores satisfy $S \in [0.0, 1.0]$. The dot product is strictly contrast-invariant (robust to brightness scaling).

---

### ALG-07: Parabolic Peak Subpixel Interpolation
- **Problem**: Discrete grid search only yields integer pixel positions and discrete angular steps ($0.5^\circ$). Need continuous sub-pixel accuracy.
- **Mathematical Model (`temp.py:10-18`, `shape_matcher.cpp:245-265`)**:
  Given three adjacent matching scores $S_{-1} = S(x - 1)$, $S_0 = S(x)$, and $S_{+1} = S(x + 1)$ with $S_0 \ge S_{-1}$ and $S_0 \ge S_{+1}$:
  Fit a 1D quadratic parabola: $y(t) = a t^2 + b t + c$ where $t \in [-1, 1]$ relative to $x$:
  $$a = rac{S_{-1} - 2S_0 + S_{+1}}{2}, \quad b = rac{S_{+1} - S_{-1}}{2}, \quad c = S_0$$
  The extremum occurs where $rac{dy}{dt} = 2at + b = 0$:
  $$\Delta t = -rac{b}{2a} = rac{S_{-1} - S_{+1}}{2(S_{-1} - 2S_0 + S_{+1})}$$
  The refined peak coordinate is:
  $$x_{subpixel} = x + \Delta t$$
  $$	ext{Refined Peak Score} = c - rac{b^2}{4a} = S_0 + rac{(S_{+1} - S_{-1})^2}{8(2S_0 - S_{-1} - S_{+1})}$$

---

### ALG-09: Early Valve Shutoff Compensation ($\Delta L$)
- **Problem**: Pneumatic fluid valves have mechanical closing latency ($\sim 22$ ms) and fluid inertia. Closing at the geometric end creates an unsightly glob.
- **Mathematical Model (`gcode_generator.cpp:148-176`)**:
  Let polyline points be $\mathbf{P}_0, \mathbf{P}_1, \dots, \mathbf{P}_N$ with cumulative arc length $d_i = \sum_{j=1}^i \|\mathbf{P}_j - \mathbf{P}_{j-1}\|$.
  Total length: $L_{total} = d_N$.
  Shutoff threshold: $L_{shutoff} = \max(0.0, L_{total} - \Delta L)$.
  Along segment $i$ where $d_{i-1} < L_{shutoff} \le d_i$:
  $$lpha = rac{L_{shutoff} - d_{i-1}}{d_i - d_{i-1}} \in [0, 1]$$
  $$\mathbf{P}_{shutoff} = \mathbf{P}_{i-1} + lpha (\mathbf{P}_i - \mathbf{P}_{i-1})$$
  The motion generator emits:
  1. `G1 X<P_shutoff.x> Y<P_shutoff.y> F<feed_rate>`
  2. `M9 ; Valve OFF (Early shutoff Delta L = 1.500 mm)`
  3. `G1 X<P_i.x> Y<P_i.y> F<feed_rate>`
  Residual fluid in the nozzle tip is smoothly laid down across the final $\Delta L$ traverse distance, leaving a flat, uniform bead.
