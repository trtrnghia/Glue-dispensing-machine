# Computer Vision Pipeline & Template Matching

## 1. Pipeline Overview

The vision pipeline generates synthetic training templates directly from CAD geometry and matches them against camera captures with rotation and translation invariance:

```
3D STEP Model
     │
     ▼ (HLR Projection)
Projected 2D Wireframe
     │
     ▼ (Rasterization & Anti-aliasing)
Synthetic Greyscale Template (model_image.png)
     │
     ▼ (Feature Extraction: Sobel Gradients)
Multi-Level Template Feature Pyramid (Levels 0, 1, 2)
     │
     ├─────────────────────────────────────────┐
     │ (Template Pyramid)                      │
     ▼                                         ▼
Camera Frame Capture                   Offline Job Package
     │
     ▼ (Preprocess: Sobel & Normalized Gradients)
Target Gradient Vector Map (nx, ny)
     │
     ▼ (Coarse Search: Level 2, Step 3 deg)
Candidate Poses [(u, v, theta, score)]
     │
     ▼ (Fine Search: Level 0, Step 0.5 deg)
Refined Pose (u_best, v_best, theta_best, score)
     │
     ▼ (Tilt & Safety Evaluation)
TiltRejector (Score >= 0.82, in-bounds)
     ├── Passed ──> Coordinate Mapping & Motion Dispatch
     └── Failed ──> Safety Interlock Halt
```

---

## 2. 2D CAD Projection (HLR)

OpenCASCADE's `HLRBRep_Algo` computes the visible line projections:
- **Projector Configuration**:
  An orthographic projector `HLRAlgo_Projector` is aligned with the working face outward normal $\hat{\mathbf{n}}$ and local $Y$ axis:
  ```cpp
  gp_Ax2 view_axes(face_origin, face_normal, face_axis_x);
  HLRAlgo_Projector projector(view_axes);
  ```
- **Edge Partitioning**:
  - `Visible`: Edges unobstructed from camera viewpoint (dispense path boundaries).
  - `Silhouette`: Profile edges defining workpiece outline.
  - `Hidden`: Internal or occluded edges discarded during template rendering.

---

## 3. Template Rasterization & Feature Extraction

### Raster Generator
1. Calculates bounding box of all visible/silhouette segments in CAD local coordinates: $[x_{min}, x_{max}] \times [y_{min}, y_{max}]$.
2. Determines image canvas dimensions based on resolution $k$ ($\text{px}/\text{mm}$) and padding $p$:
   $$W = \lceil (x_{max} - x_{min}) \cdot k + 2p \rceil$$
   $$H = \lceil (y_{max} - y_{min}) \cdot k + 2p \rceil$$
3. Draws lines and arc samples with anti-aliasing (`cv::LINE_AA`) and thickness (default 2 px).
4. Applies slight Gaussian blur ($\sigma = 0.8$) to simulate realistic camera optical point spread function (PSF).

### Template Trainer
Constructs a 3-level Gaussian image pyramid ($L_0, L_1, L_2$) using `cv::pyrDown`:
For each level:
1. Calculates horizontal ($G_x$) and vertical ($G_y$) derivatives with Sobel filters.
2. Magnitude $M = \sqrt{G_x^2 + G_y^2}$ is computed.
3. Edge pixels with magnitude above threshold ($M > 30.0$) are sampled.
4. Normalized unit gradients are stored:
   $$n_x = \frac{G_x}{M}, \quad n_y = \frac{G_y}{M}$$
5. Stored features:
   $$\mathcal{F} = \left\{ (\Delta u_i, \Delta v_i, n_{x,i}, n_{y,i}, w_i) \mid i = 1 \dots N \right\}$$
   where offsets $\Delta u_i, \Delta v_i$ are relative to reference center $(u_{ref}, v_{ref})$.

---

## 4. Coarse-to-Fine Shape Matcher

### Similarity Score Formulation
At candidate pose $(u, v, \theta)$, the similarity score $S$ measures normalized gradient alignment between rotated template features and target image gradients:
$$S(u, v, \theta) = \frac{1}{|\mathcal{F}|} \sum_{i=1}^{|\mathcal{F}|} \max\left(0, \mathbf{n}_{target}(u + \Delta u_i^\theta, v + \Delta v_i^\theta) \cdot \mathbf{n}_i^\theta\right)$$
where:
$$\begin{bmatrix} \Delta u_i^\theta \\ \Delta v_i^\theta \end{bmatrix} = \begin{bmatrix} \cos\theta & -\sin\theta \\ \sin\theta & \cos\theta \end{bmatrix} \begin{bmatrix} \Delta u_i \\ \Delta v_i \end{bmatrix}, \quad \begin{bmatrix} n_{x,i}^\theta \\ n_{y,i}^\theta \end{bmatrix} = \begin{bmatrix} \cos\theta & -\sin\theta \\ \sin\theta & \cos\theta \end{bmatrix} \begin{bmatrix} n_{x,i} \\ n_{y,i} \end{bmatrix}$$

### Multi-Resolution Search Strategy
1. **Level 2 (Coarse)**:
   - Image downsampled $4\times$.
   - Angle sampled in coarse steps (default $3.0^\circ$) across full range $[0^\circ, 360^\circ)$.
   - Evaluates fast spatial grid, retaining top candidates with score $\ge 0.50$.
2. **Level 0 (Fine)**:
   - Full-resolution image.
   - Evaluates only around top candidate poses within a narrow angular window ($\pm 3.0^\circ$) in fine steps ($0.5^\circ$).
   - Quadratic polynomial peak interpolation achieves sub-pixel resolution ($< 0.2$ pixel accuracy).

---

## 5. Tilt & Distortion Rejection Interlock

Dispensing on tilted, distorted, or incorrect workpieces causes dangerous needle collisions or uneven bead geometry. `TiltRejector` enforces three safety gates:
1. **Minimum Match Score Gate**:
   $$\text{Score} \ge T_{threshold} \quad (\text{default } 0.82)$$
   Scores below $0.82$ indicate out-of-plane workpiece tilt $> 2^\circ$, optical occlusion, or defective stamping.
2. **Field-of-View Margin Gate**:
   Pose center must remain within safe camera sensor bounds (minimum 5 px from border) to prevent partial dispensing.
3. **Safety Interlock**:
   If rejected, `MatchResult::valid` is set to `false`, throwing `MatchRejectedError` upon any downstream G-code generation attempt.

