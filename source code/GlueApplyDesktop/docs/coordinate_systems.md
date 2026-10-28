# Coordinate Systems & Spatial Transformations

## 1. The Four Reference Frames

To accurately position dispensing needles onto physical parts detected by machine vision, the system manages transformations between four distinct spatial reference frames:

```
[CAD Local Frame]
    │  (Scale k, flip Y, add padding)
    ▼
[Template Image Frame]
    │  (Rotation R(theta), translation (u, v) from ShapeMatcher)
    ▼
[Camera Sensor Frame]
    │  (3x3 Planar Homography H_cam_robot)
    ▼
[Robot Machine Frame]
```

---

### Frame 1: CAD Local Coordinate System ($\mathcal{F}_{cad}$)
* **Origin**: Centroid $C_{face} = (X_c, Y_c, Z_c)$ of the selected working face in 3D world CAD space.
* **Body Center**: Prior to face picking, the 3D model can be rigidly rotated around its volumetric centroid $C_{body}$ to reorient features relative to the dispensing gantry.
* **Units**: Millimeters ($\text{mm}$).
* **Axes**:
  - $\hat{\mathbf{z}}_{local} = \hat{\mathbf{n}}$ (outward unit normal vector to the planar face)
  - $\hat{\mathbf{x}}_{local}$: In-plane vector derived from the longest bounding edge or principal inertia axis, normalized.
  - $\hat{\mathbf{y}}_{local} = \hat{\mathbf{z}}_{local} \times \hat{\mathbf{x}}_{local}$ (completing an orthonormal right-handed basis)
* **Projection of 3D CAD Point $\mathbf{P} \in \mathbb{R}^3$ to Local 2D $(x_l, y_l)$**:
  $$x_l = (\mathbf{P} - C_{face}) \cdot \hat{\mathbf{x}}_{local}$$
  $$y_l = (\mathbf{P} - C_{face}) \cdot \hat{\mathbf{y}}_{local}$$

---

### Frame 2: Template Image Coordinate System ($\mathcal{F}_{tpl}$)
* **Origin**: Top-left corner $(0, 0)$ of the generated raster template image.
* **Units**: Pixels ($\text{px}$).
* **Axes**: $+u$ directed rightwards, $+v$ directed downwards.
* **Parameters**:
  - $k$: Resolution scale factor ($\text{pixels} / \text{mm}$)
  - $p$: Margin padding ($\text{pixels}$)
  - $[x_{min}, x_{max}] \times [y_{min}, y_{max}]$: Bounding box of the projected CAD geometry in $\mathcal{F}_{cad}$.
* **Forward Mapping $\mathcal{F}_{cad} \to \mathcal{F}_{tpl}$**:
  $$u_{tpl} = (x_l - x_{min}) \cdot k + p$$
  $$v_{tpl} = (y_{max} - y_l) \cdot k + p$$
* **Inverse Mapping $\mathcal{F}_{tpl} \to \mathcal{F}_{cad}$**:
  $$x_l = \frac{u_{tpl} - p}{k} + x_{min}$$
  $$y_l = y_{max} - \frac{v_{tpl} - p}{k}$$
* **Reference Center**:
  The CAD origin $(0, 0)$ maps to template center coordinates:
  $$u_{ref} = (0 - x_{min}) \cdot k + p, \quad v_{ref} = (y_{max} - 0) \cdot k + p$$

---

### Frame 3: Camera Sensor Coordinate System ($\mathcal{F}_{cam}$)
* **Origin**: Top-left corner of the camera matrix.
* **Units**: Pixels ($\text{px}$).
* **Transformation from Template to Camera**:
  Given estimated workpiece pose from `ShapeMatcher`: $(u_{match}, v_{match}, \theta_{deg})$:
  $$\begin{bmatrix} \Delta u \\ \Delta v \end{bmatrix} = \begin{bmatrix} u_{tpl} - u_{ref} \\ v_{tpl} - v_{ref} \end{bmatrix}$$
  $$\begin{bmatrix} u_{cam} \\ v_{cam} \end{bmatrix} = \begin{bmatrix} \cos\theta & -\sin\theta \\ \sin\theta & \cos\theta \end{bmatrix} \begin{bmatrix} \Delta u \\ \Delta v \end{bmatrix} + \begin{bmatrix} u_{match} \\ v_{match} \end{bmatrix}$$

---

### Frame 4: Robot Machine Coordinate System ($\mathcal{F}_{robot}$)
* **Origin**: Machine home / Gantry origin $(0, 0, 0)$.
* **Units**: Millimeters ($\text{mm}$).
* **Axes**: $+X$ along gantry traverse, $+Y$ along bridge traverse, $+Z$ vertical clearance.
* **Planar Camera-to-Robot Homography ($H_{cam\_robot}$)**:
  For workpieces lying on the machine bed at constant focal height $Z_{bed}$:
  $$\begin{bmatrix} X_r \\ Y_r \\ 1 \end{bmatrix} \sim \begin{bmatrix} h_{11} & h_{12} & h_{13} \\ h_{21} & h_{22} & h_{23} \\ h_{31} & h_{32} & h_{33} \end{bmatrix} \begin{bmatrix} u_{cam} \\ v_{cam} \\ 1 \end{bmatrix}$$
  $$X_r = \frac{h_{11} u_{cam} + h_{12} v_{cam} + h_{13}}{h_{31} u_{cam} + h_{32} v_{cam} + h_{33}}, \quad Y_r = \frac{h_{21} u_{cam} + h_{22} v_{cam} + h_{23}}{h_{31} u_{cam} + h_{32} v_{cam} + h_{33}}$$

---

## 2. Homography Calibration Workflow

Camera-to-robot mapping is calibrated using 4 or more known touch-off fiducial coordinates:
1. Dispenser moves needle to 4 distinct fiducial points on the calibration grid: $(X_{r,i}, Y_{r,i})$.
2. The vision system records pixel positions of each fiducial: $(u_i, v_i)$.
3. Direct Linear Transformation (DLT) or OpenCV's `findHomography` computes the optimal $3 \times 3$ matrix $H_{cam\_robot}$ minimizing reprojection error:
   $$\min_H \sum_{i=1}^N \left\| \mathbf{P}_{r,i} - \frac{H \mathbf{p}_{c,i}}{(H \mathbf{p}_{c,i})_z} \right\|^2$$
4. The matrix is persisted in `CameraCalibration` within `job_config.json`.
