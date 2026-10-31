# Data Flow & Coordinate Transformations — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `modules/shared_types/include/shared_types/coordinate_transform.hpp`, `geometry_types.hpp`, `GlueApplyDesktop/docs/coordinate_systems.md`

---

## 1. The Five Spatial Reference Frames

The GLUE01 architecture seamlessly maps coordinates across **five independent spatial frames** from 3D CAD design down to physical robot gantry actuators:

```
[Frame 1: CAD Local Frame (F_cad)]  (Units: mm, Origin: C_face)
       │
       │  Forward: u = (x_l - x_min)*k + p ; v = (y_max - y_l)*k + p
       │  Inverse: x_l = (u - p)/k + x_min ; y_l = y_max - (v - p)/k
       ▼
[Frame 2: Template Image Frame (F_tpl)]  (Units: px, Origin: Top-Left)
       │
       │  Rotation R(theta) & translation (u_match, v_match) from ShapeMatcher
       ▼
[Frame 3: Camera Sensor Frame (F_cam)]  (Units: px, Origin: Top-Left Sensor)
       │
       │  Conveyor tracking & velocity drift compensation (-4.2 px/frame)
       ▼
[Frame 4: Conveyor Tracking Frame (F_work)]  (Units: px, Dynamic World Time)
       │
       │  3x3 Planar Hand-Eye Homography Matrix H_cam_robot
       ▼
[Frame 5: Robot Machine Frame (F_robot)]  (Units: mm, Origin: Machine Home 0,0,0)
```

---

## 2. Mathematical Coordinate Transformation Formulations

### Frame 1 $	o$ Frame 2: CAD Local to Template Pixel
- **CAD Local Origin ($C_{face}$)**: The centroid of the selected planar face: $C_{face} = (X_c, Y_c, Z_c) \in \mathbb{R}^3$.
- **Orthonormal Basis**:
  - $\hat{\mathbf{z}}_{local} = \hat{\mathbf{n}}$ (outward unit normal to the face plane)
  - $\hat{\mathbf{x}}_{local}$: In-plane unit vector along the longest bounding edge or principal inertia axis
  - $\hat{\mathbf{y}}_{local} = \hat{\mathbf{z}}_{local} 	imes \hat{\mathbf{x}}_{local}$ (completing a right-handed orthonormal triad)
- **3D World CAD Point $\mathbf{P} \in \mathbb{R}^3$ to Local 2D $(x_l, y_l)$**:
  $$x_l = (\mathbf{P} - C_{face}) \cdot \hat{\mathbf{x}}_{local}$$
  $$y_l = (\mathbf{P} - C_{face}) \cdot \hat{\mathbf{y}}_{local}$$
- **Mapping Local 2D $(x_l, y_l)$ to Template Pixel $(u_{tpl}, v_{tpl})$**:
  $$u_{tpl} = (x_l - x_{min}) \cdot k + p$$
  $$v_{tpl} = (y_{max} - y_l) \cdot k + p$$
  where $k = 	ext{pixels\_per\_mm}$ (default $5.0$ px/mm) and $p = 	ext{padding\_px}$ (default $40$ px).
- **Template Reference Center**:
  $$u_{ref} = (0 - x_{min}) \cdot k + p, \quad v_{ref} = (y_{max} - 0) \cdot k + p$$

### Frame 2 $	o$ Frame 3: Template Pixel to Camera Sensor Pixel
Given the estimated workpiece pose from `ShapeMatcher`: $(u_{match}, v_{match}, 	heta_{deg})$:
$$egin{bmatrix} \Delta u \ \Delta v \end{bmatrix} = egin{bmatrix} u_{tpl} - u_{ref} \ v_{tpl} - v_{ref} \end{bmatrix}$$
$$egin{bmatrix} u_{cam} \ v_{cam} \end{bmatrix} = s egin{bmatrix} \cos	heta & -\sin	heta \ \sin	heta & \cos	heta \end{bmatrix} egin{bmatrix} \Delta u \ \Delta v \end{bmatrix} + egin{bmatrix} u_{match} \ v_{match} \end{bmatrix}$$

### Frame 3 $	o$ Frame 4: Camera Sensor to Conveyor Tracking
On the moving conveyor belt, workpieces drift with velocity $ec{v}_{conv} pprox (-163.4 	ext{ mm/s}, 0) pprox (-4.2 	ext{ px/frame}, 0)$ at 30 FPS:
$$cx(t + \Delta t) = cx(t) + v_{belt, x} \cdot \Delta t$$
The tracking frame locks rigidly onto each physical workpiece using the **Rigid Geometric Anchor** formulation:
$$egin{bmatrix} u_{work}(t) \ v_{work}(t) \end{bmatrix} = egin{bmatrix} cx(t) \ cy(t) \end{bmatrix} + s \cdot \mathbf{R}(	heta) \cdot egin{bmatrix} x_{cad} \cdot k \ -y_{cad} \cdot k \end{bmatrix}$$

### Frame 3/4 $	o$ Frame 5: Camera/Conveyor to Robot Machine Frame (Homography)
The 2D camera plane is mapped to the physical machine bed via a $3 	imes 3$ planar homography matrix $\mathbf{H}_{cam\_robot}$:
$$egin{bmatrix} X_{robot} \ Y_{robot} \ 1 \end{bmatrix} \sim egin{bmatrix} h_{11} & h_{12} & h_{13} \ h_{21} & h_{22} & h_{23} \ h_{31} & h_{32} & h_{33} \end{bmatrix} egin{bmatrix} u_{cam} \ v_{cam} \ 1 \end{bmatrix}$$
$$X_{robot} = rac{h_{11} u_{cam} + h_{12} v_{cam} + h_{13}}{h_{31} u_{cam} + h_{32} v_{cam} + h_{33}}, \quad Y_{robot} = rac{h_{21} u_{cam} + h_{22} v_{cam} + h_{23}}{h_{31} u_{cam} + h_{32} v_{cam} + h_{33}}$$

---

## 3. Data Transformation Lifecycle Pipeline

```mermaid
flowchart LR
    subgraph S1 ["1. Input Data"]
        STEP["STEP CAD Model (.step)"]
    end
    subgraph S2 ["2. Topological Extraction"]
        FACE["WorkingFace (Center, Normal, Axes)"]
        PATHS["std::vector<DispensePath>"]
        HLR["HlrResult (Visible Edges)"]
    end
    subgraph S3 ["3. Vision Synthesis"]
        RAST["Synthetic Raster cv::Mat (CV_8UC1)"]
        PYR["VisionTemplate (3-Level Gradient Pyramid)"]
    end
    subgraph S4 ["4. Machine Package"]
        PKG["JobPackage (.json, .dxf, .png)"]
    end
    subgraph S5 ["5. Online Execution"]
        FRAME["Camera Frame cv::Mat"]
        POSE["MatchResult (u, v, theta, score)"]
        ROBOT_PTS["Robot Waypoints (X, Y, Z mm)"]
        GCODE["RS-274 G-Code / RobotPoint Binary"]
    end

    STEP --> FACE & PATHS & HLR
    HLR --> RAST --> PYR
    FACE & PATHS & PYR --> PKG
    PKG & FRAME --> POSE
    POSE & PATHS --> ROBOT_PTS --> GCODE
```
