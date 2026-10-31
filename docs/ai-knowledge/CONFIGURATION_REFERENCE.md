# Configuration Reference & Parameter Dictionaries — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `motion_types.hpp`, `vision_types.hpp`, `Configuration.h`, `testhalcon/test.py`

---

## 1. Motion & Dispensing Parameters (`MotionConfig`)

| Parameter Name | Type | Default Value | Units | Valid Range | Source Location | Effect on System Behavior |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `feed_rate` | `double` | `1200.0` | mm/min | `(0, 10000]` | `motion_types.hpp:12` | Dispensing feed rate during `G1` extrusion moves |
| `rapid_feed` | `double` | `3000.0` | mm/min | `(0, 20000]` | `motion_types.hpp:13` | High-speed traverse feed rate during `G0` transit |
| `z_safe` | `double` | `20.0` | mm | `> z_work` | `motion_types.hpp:10` | Z height during rapid positioning (needle retracted) |
| `z_work` | `double` | `2.0` | mm | `< z_safe` | `motion_types.hpp:11` | Z height during active fluid extrusion (gap clearance) |
| `valve_open_delay_ms` | `int` | `100` | ms | `[0, 5000]` | `motion_types.hpp:14` | Dwell time (`G4 P..`) after `M8` before needle moves |
| `valve_close_delay_ms`| `int` | `50` | ms | `[0, 5000]` | `motion_types.hpp:15` | Dwell time (`G4 P..`) after `M9` for vacuum suck-back |
| `valve_close_advance_mm`| `double`| `1.0` | mm | `[0.0, 50.0]`| `motion_types.hpp:16` | $\Delta L$ shutoff advance: closes valve early to bleed pressure |
| `x_min`, `x_max` | `double` | `0.0`, `500.0` | mm | `x_max > x_min`| `motion_types.hpp:18` | Machine physical X gantry envelope limits |
| `y_min`, `y_max` | `double` | `0.0`, `500.0` | mm | `y_max > y_min`| `motion_types.hpp:20` | Machine physical Y bridge envelope limits |
| `z_min`, `z_max` | `double` | `-10.0`, `200.0`| mm | `z_max > z_min`| `motion_types.hpp:22` | Machine physical Z vertical traverse limits |

---

## 2. Vision & Template Matching Parameters (`VisionConfig`)

| Parameter Name | Type | Default Value | Units | Valid Range | Source Location | Effect on System Behavior |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `pixels_per_mm` | `double` | `5.0` | px/mm | `(0.1, 50.0]`| `vision_types.hpp:118` | Resolution scale factor $k$ converting CAD mm to raster pixels |
| `padding_px` | `int` | `40` | px | `[0, 500]` | `vision_types.hpp:119` | Border margin around CAD silhouette canvas |
| `pyramid_levels` | `int` | `3` | - | `[1, 5]` | `vision_types.hpp:120` | Number of Gaussian downsampling levels (0 = 1x, 1 = 0.5x, 2 = 0.25x) |
| `angle_min_deg` | `double` | `0.0` | deg | `[-180, 180]`| `vision_types.hpp:121` | Minimum angular search limit |
| `angle_max_deg` | `double` | `360.0` | deg | `(min, 720]` | `vision_types.hpp:122` | Maximum angular search limit |
| `angle_step_coarse_deg`| `double`| `3.0` | deg | `[0.5, 15.0]`| `vision_types.hpp:123` | Angular sampling increment during coarse pyramid search |
| `angle_step_fine_deg` | `double` | `0.5` | deg | `[0.05, 2.0]`| `vision_types.hpp:124` | Angular sampling increment during fine sub-pixel search |
| `match_score_threshold`| `double`| `0.82` | - | `[0.10, 1.0]`| `vision_types.hpp:125` | Minimum similarity score required by `TiltRejector` |
| `gaussian_sigma` | `double` | `0.8` | px | `[0.0, 5.0]` | `vision_types.hpp:127` | Optical point spread simulation blur kernel |

---

## 3. Conveyor Simulation Parameters (`testhalcon/test.py`)

| Parameter Name | Type | Value | Units | Source Location | Effect on System Behavior |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `v_dispense_mms` | `float` | `373.0` | mm/s | `test.py:546` | Real-time circular dispensing speed (~22380 mm/min) |
| `v_travel_mms` | `float` | `1000.0` | mm/s | `test.py:547` | Rapid traverse G0 speed (~60000 mm/min) |
| `scale_px_mm` | `float` | `0.771` | px/mm | `test.py:548` | Camera optical scale on conveyor surface |
| `drift_px_frame` | `float` | `-4.2` | px/frame | `test.py:567` | Linear workpiece drift rate along $-X$ axis |
| `gate_distance_px`| `float` | `45.0` | px | `test.py:569` | Associative tracking distance threshold |
| `boundary_cutoff_px`| `float`| `40.0` | px | `test.py:604` | X threshold below which workpieces are immediately purged |
| `concentric_r_glue`| `float` | `47.5` | mm | `test.py:529` | Radius of target circular seal bead (70 coordinate points) |

---

## 4. Firmware Machine Configuration (`Marlin/Configuration.h`)

| Firmware Macro | Value | File Location | Hardware Effect |
| :--- | :--- | :--- | :--- |
| `#define MOTHERBOARD` | `BOARD_RAMPS_14_EFB` | `Configuration.h:134` | Selects RAMPS 1.4 / MKS Gen L V1.0 pinout mapping |
| `#define SERIAL_PORT` | `0` | `Configuration.h:69` | Routes primary communication to USB UART ATmega16U2/FT232 |
| `#define BAUDRATE` | `250000` | `Configuration.h:77` | 250k baud communication rate (supported by `GcodeExecute.cpp`) |
| `#define DEFAULT_AXIS_STEPS_PER_UNIT` | `{ 80, 80, 400, 500 }`| `Configuration.h:743` | 80 steps/mm for GT2 20T pully & 1/16 microstepping on X & Y |
| `#define DEFAULT_MAX_FEEDRATE` | `{ 300, 300, 10, 25 }` | `Configuration.h:750` | Maximum hardware step frequencies (mm/s) |
| `#define DEFAULT_MAX_ACCELERATION` | `{ 3000, 3000, 100, 10000 }` | `Configuration.h:758` | Motion planner trapezoidal acceleration (mm/s²) |
| `#define PREVENT_COLD_EXTRUSION` | Defined (`EXTRUDE_MINTEMP 170`)| `Configuration.h:585` | Blocks cold extrusion unless overridden by `M302 S0` |
