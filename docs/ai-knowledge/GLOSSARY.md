# Technical Glossary & Domain Terminology — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** Industry Standards, OpenCASCADE, OpenCV, Marlin Documentation

---

## A
- **AP214 / AP242**: ISO 10303 STEP data exchange standards for mechanical engineering and automotive design, representing exact B-Rep boundary curves and surfaces.
- **Arc-Length Parameterization**: Tracking physical distance traveled along a curved polyline ($s = \int \|\mathbf{r}'(t)\| dt$) rather than arbitrary curve parameters $t$.

## B
- **B-Rep (Boundary Representation)**: A solid modeling method representing geometric shapes by their enclosing topological boundaries (Solids, Shells, Faces, Wires, Edges, Vertices).
- **Body Center Rotation**: Rigid body transformation rotating a 3D CAD model around its volumetric or surface center of mass rather than arbitrary CAD world coordinates $(0, 0, 0)$.
- **BRepGProp**: OpenCASCADE package providing algorithms for evaluating global volume, surface, and linear inertia properties and centers of mass.

## C
- **Cold Extrusion Prevention (`M302 S0`)**: A safety mechanism in 3D printer firmware preventing extruder motor movement when the hotend temperature is below `EXTRUDE_MINTEMP` (default $170^\circ\text{C}$). Overridden by `M302 S0` for ambient room-temperature fluid dispensing.
- **Continuous Path Chaining**: Reordering a collection of disjoint edge segments into an uninterrupted sequential polyline to minimize needle lift/plunge cycles.

## D
- **Diaphragm Dispensing Valve**: A fast-acting pneumatic fluid control valve featuring an internal flexible diaphragm that opens and seals cleanly without fluid dripping.
- **Direct Linear Transformation (DLT)**: An algebraic algorithm used to estimate the 8 independent parameters of a $3 \times 3$ planar homography matrix from 4 or more known point correspondences.
- **Directional Gradient Matching**: An edge-based template matching algorithm evaluating the dot product between normalized unit gradient vectors ($\mathbf{n} = \nabla I / \|\nabla I\|$), achieving illumination invariance.

## E
- **Early Valve Shutoff ($\Delta L$)**: Closing the dispensing valve a distance $\Delta L$ prior to reaching the geometric end of a toolpath, allowing residual line pressure to extrude the final bead cleanly.

## F
- **Fiducial Point**: A distinct reference mark on the machine calibration bed with known physical machine coordinates used for hand-eye optical calibration.
- **Finite State Machine (FSM)**: A discrete control architecture governing nozzle movement across defined states (`IDLE`, `TRAVELING`, `DISPENSING`, `COMPLETED`).

## H
- **Hidden Line Removal (HLR)**: Computer graphics algorithm determining which edges of a 3D solid are visible or occluded from a specific 2D camera viewpoint.
- **Homography Matrix ($\mathbf{H}$)**: A $3 \times 3$ projective transformation matrix mapping points on a 2D plane (camera sensor pixels) to another 2D plane (robot machine bed millimeters).

## I
- **Ignore Local Polarity**: A shape matching metric mode that evaluates the absolute value of the gradient dot product ($|\mathbf{n}_{target} \cdot \mathbf{n}_{tpl}|$), matching dark-to-light and light-to-dark edges identically.

## J
- **Job Package**: A portable self-contained archive directory containing CAD metadata, master configuration (`job_config.json`), toolpaths (`dispense_path.json`), template images, and preview renders.

## M
- **MKS Gen L V1.0**: An all-in-one 3D printer controller board combining an Atmel ATmega2560 microcontroller with 5 pluggable stepper driver slots, compatible with the RAMPS 1.4 pinout.

## P
- **Parabolic Peak Interpolation**: Fitting a 1D quadratic curve through 3 adjacent discrete correlation scores to estimate continuous sub-pixel peak locations.
- **Pyramid Level (Gaussian Image Pyramid)**: Successive downsampled representations of an image (e.g. $1\times, 0.5\times, 0.25\times$), accelerating search speeds by performing initial coarse candidate filtering at lower resolutions.

## R
- **Rigid Geometric Anchor**: Locking toolpath annotations directly to a workpiece's dynamic center $(cx, cy)$ and rotation angle $\theta$, eliminating accumulated drift error on moving conveyors.
- **RobotPoint**: A compact 36-byte binary packet structure representing a real-time motion waypoint streamed at 1,000 Hz with mandatory CRC-16 error checking.
- **RS-274**: The standard industrial machine programming dialect (commonly called G-code) defining motion commands (`G0`, `G1`), coordinate modes (`G90`, `G21`), and auxiliary triggers (`M8`, `M9`).

## S
- **Shoelace Formula**: A mathematical algorithm determining the 2D area and centroid of a non-self-intersecting polygon from its ordered vertex coordinates.
- **Suck-Back**: A momentary vacuum pulse applied to the fluid chamber when the dispensing valve closes, preventing drool or stringing.

## T
- **TiltRejector**: A safety gate that evaluates workpiece match score ($S \ge 0.82$) and boundary margins, immediately aborting motion dispatch if out-of-plane tilting is detected.

## Z
- **Zero G-Code Mandate**: Replacing ASCII G-code strings with fixed-size binary packets to eliminate microcontroller string parsing overhead, buffer starvation, and timing jitter.
