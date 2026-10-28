# G-Code Generation & Fluid Valve Timing

## 1. RS-274 Dialect Specification

The motion dispatcher generates industrial RS-274 standard G-code compatible with CNC motion controllers, LinuxCNC, RepRap/Marlin, and robotic dispensing gantries.

### Standard Command Set
| Command | Parameter | Function | Description |
| :--- | :--- | :--- | :--- |
| `G21` | - | Set Units to Millimeters | Enforces metric coordinate system |
| `G90` | - | Absolute Positioning | All moves reference machine origin $(0, 0, 0)$ |
| `G0` | `X.. Y.. Z.. F..` | Rapid Positioning | High-speed traverse at `rapid_feed` rate (needle retracted) |
| `G1` | `X.. Y.. Z.. F..` | Linear Interpolation | Controlled dispensing feed move at `feed_rate` |
| `G4` | `P<ms>` | Dwell | Millisecond dwell for pneumatic valve pressurization/bleed |
| `M8` | - | Dispense Valve ON | Energizes solenoid / starts pneumatic dispenser pressure |
| `M9` | - | Dispense Valve OFF | De-energizes solenoid / opens vacuum suck-back circuit |
| `M2` | - | Program End | Terminates execution, turns off peripherals |

---

## 2. Early Valve Shutoff Timing ($\Delta L$)

Due to fluid viscosity and pneumatic tube compliance, closing the dispensing valve does not instantly stop fluid extrusion. If the valve closes at the exact geometric endpoint of a path, excess fluid pools at the end, creating an unsightly and defective blob or preventing parts from mating properly.

To solve this, `GcodeGenerator` implements **Early Valve Shutoff Compensation**:

```
Path Start                                Valve OFF (M9)             Path End
    o───────────────────────────────────────────X───────────────────────────o
    │<────────── (L_total - Delta_L) ──────────>│<─────── Delta_L ─────────>│
    [Valve ON (M8)]                               [Residual pressure extrudes
                                                   remaining bead cleanly]
```

### Mathematical Formulation
1. Let $L_{total} = \sum_{i=1}^N \|\mathbf{P}_i - \mathbf{P}_{i-1}\|$ be the total path length.
2. The shutoff arc length is:
   $$L_{shutoff} = \max\left(0, L_{total} - \Delta L\right)$$
3. As the dispenser advances along segments, the generator tracks cumulative distance $d_{curr}$.
4. When $d_{prev} < L_{shutoff} \le d_{curr}$, the exact split point $\mathbf{P}_{shutoff}$ along that segment is interpolated:
   $$\alpha = \frac{L_{shutoff} - d_{prev}}{d_{curr} - d_{prev}}$$
   $$\mathbf{P}_{shutoff} = \mathbf{P}_{prev} + \alpha (\mathbf{P}_{curr} - \mathbf{P}_{prev})$$
5. The generator emits:
   ```gcode
   G1 X<P_shutoff.x> Y<P_shutoff.y> F<feed_rate>
   M9 ; Valve OFF (Early shutoff Delta L = 1.500 mm)
   G1 X<P_curr.x> Y<P_curr.y> F<feed_rate>
   ```
6. The needle continues moving through $\Delta L$ while residual line pressure bleeds off, leaving a perfectly uniform bead thickness with zero tailing or pooling.

---

## 3. Dispensing Cycle Sequence

For each discrete dispensing toolpath, the generator outputs:
1. **Rapid to Start**:
   ```gcode
   G0 X<x_start> Y<y_start> F<rapid_feed>
   ```
2. **Plunge to Working Height**:
   ```gcode
   G0 Z<z_work>
   ```
3. **Open Valve & Dwell**:
   ```gcode
   M8 ; Valve ON
   G4 P<valve_open_delay_ms> ; Pressure stabilization dwell
   ```
4. **Dispense Along Trajectory**:
   Interpolated `G1` commands up to shutoff threshold.
5. **Early Shutoff**:
   `M9 ; Valve OFF` at $(L_{total} - \Delta L)$.
6. **Finish Path & Snuff Dwell**:
   ```gcode
   G1 X<x_end> Y<y_end> F<feed_rate>
   G4 P<valve_close_delay_ms> ; Vacuum suckback stabilization
   ```
7. **Safe Retract**:
   ```gcode
   G0 Z<z_safe> F<rapid_feed>
   ```

---

## 4. Safety Validation & Limits

Before any G-code line is produced, `validate_safety()` verifies:
- Machine envelope boundaries:
  $$X_{min} \le X_i \le X_{max}, \quad Y_{min} \le Y_i \le Y_{max}, \quad Z_{min} \le Z_{work} < Z_{safe} \le Z_{max}$$
- Any out-of-bounds point immediately raises `WorkspaceViolationError`.
- Finite numerical checks: Any `NaN` or `Inf` throws `InvalidShapeError`.
- Max velocity checks: Feed rates exceeding machine capabilities throw `InvalidMotionConfigError`.

