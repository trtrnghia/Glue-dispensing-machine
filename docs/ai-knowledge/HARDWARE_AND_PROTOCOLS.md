# Hardware Specifications & Motion Protocols — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `generate_datn_docx.py` Ch. 2, `Cad/Electrical cabinet/build_enclosure.py`, `Marlin-2.1.2.5/Configuration.h`

---

## 1. Mechanical Gantry & Actuators

```
[X-Axis Gantry: 500 mm Travel]
  ├── Frame: Heavy-duty 40x80 V-Slot Aluminum Profile + 8mm Steel Brackets
  ├── Linear Motion: 2x MGN15H-C Linear Ball Guide Rails
  ├── Transmission: GT2 6mm Neoprene Timing Belt + 20T 5mm Bore Pulleys
  └── Motor: NEMA 23 (Model 57HS22), 2.2 N.m Holding Torque, 2-Phase 1.8 deg

[Y-Axis Bridge: 500 mm Travel]
  ├── Linear Motion: 2x MGN15H-C Linear Ball Guide Rails
  ├── Transmission: GT2 Timing Belt + 20T Pulley
  └── Motor: NEMA 23 (Model 57HS22), 2.2 N.m Holding Torque

[Z-Axis Plunge: 100 mm Travel]
  ├── Linear Motion: Dual 8mm Hardened Linear Shafts + LM8UU Bearings
  ├── Transmission: T8x8 Lead Screw (2mm Pitch, 4 Starts, 8mm Lead)
  └── Motor: NEMA 17 Stepper Motor with 5-to-8mm Flexible Coupler
```

### 1.1 Motor Torque & Inertia Calculations (`generate_datn_docx.py:515-528`)
- Moving carriage mass: $m = 2.8$ kg.
- Designed acceleration: $a = 3.0 	ext{ m/s}^2$.
- Pulley pitch radius: $r = 6.36$ mm ($D = 12.72$ mm).
- Friction torque on linear guide rails: $M_{load} pprox 0.08$ N.m.
- Mechanical safety factor: $K_{safety} = 1.8$.
- Total required torque:
  $$M_{motor} = \left(M_{load} + rac{J_{total} \cdot a}{r}ight) \cdot K_{safety} \ge 1.25 	ext{ N.m}$$
- Selected motor: **NEMA 23 57HS22** rated at $2.2$ N.m, delivering a $>75\%$ torque margin at maximum rapid traverse speeds.

---

## 2. Electrical Architecture & Control Cabinet

The system features an IP54-rated, 2-level 3D-printed enclosure generated parametrically via `Cad/Electrical cabinet/build_enclosure.py` ($244 	ext{ mm} 	imes 118 	ext{ mm} 	imes 107 	ext{ mm}$):

```
+-------------------------------------------------------------------------+
| UPPER COMPARTMENT (Logic & Control Level - Z = 49 to 99 mm)             |
|   - Makerbase MKS Gen L V1.0 Controller Board (ATmega2560 MCU)          |
|   - AC-01A Main Power Inlet with Rocker Switch & 10A Cartridge Fuse     |
|   - Optical Isolation Optocouplers & Omron 24VDC Relays                 |
|   - Front USB Type-B Port Cutout for Host PC Communication              |
+-------------------------------------------------------------------------+
| HORIZONTAL DIVIDER PLATE (4.0 mm Thickness with Wiring Pass-Throughs)   |
+-------------------------------------------------------------------------+
| LOWER COMPARTMENT (Power & Drive Level - Z = 0 to 45 mm)                |
|   - MeanWell S-120-24 Switching Power Supply (24VDC / 5A)               |
|   - MeanWell LRS-48 Industrial Power Supply (48VDC / 10A, 480W)         |
|   - 2x Leadshine DM542 Digital Microstepping Stepper Drivers            |
|   - 120 mm Exhaust Cooling Fan with Dust Filter                         |
+-------------------------------------------------------------------------+
```

### 2.1 MKS Gen L V1.0 Pinout Allocation
- **X-Axis Driver Slot**: Step Pin `D54` (`PF0`), Dir Pin `D55` (`PF1`), Enable Pin `D38` (`PD7`).
- **Y-Axis Driver Slot**: Step Pin `D60` (`PF6`), Dir Pin `D61` (`PF7`), Enable Pin `D56` (`PF2`).
- **Z-Axis Driver Slot**: Step Pin `D46` (`PL3`), Dir Pin `D48` (`PL1`), Enable Pin `D62` (`PK0`).
- **Dispense Valve Control**: Digital Pin `D8` / `D9` (MOSFET Power Output) driving the 24VDC pneumatic solenoid valve via optoisolator.
- **Limit Switches**: X-Min `D3` (`PE5`), Y-Min `D14` (`PJ1`), Z-Min `D18` (`PD3`).

---

## 3. Fluid Dispensing & Pneumatics System

- **Adhesive Tank**: SUS304 Stainless Steel pressure vessel (2.0 Liters), maximum rated pressure 8.0 bar.
- **Pressure Regulator**: SMC Digital High-Precision Pressure Regulator ($0.0 - 5.0$ bar).
- **Dispensing Valve**: High-speed Pneumatic Diaphragm Valve (Musashi / San-Ei) featuring instantaneous zero-drip suck-back.
- **Valve Timing Latencies (Experimentally Measured)**:
  - Valve Opening Latency ($t_{open}$): $18.0 \pm 1.5$ ms.
  - Valve Closing Latency ($t_{close}$): $22.0 \pm 1.8$ ms.
  - Compensated in software via `valve_open_delay_ms` ($100$ ms stabilization) and `valve_close_advance_mm` ($\Delta L = 1.0 - 1.5$ mm).

---

## 4. Communication Protocols: RS-274 vs Zero G-Code

| Specification Metric | Standard RS-274 ASCII Stream (`GcodeExecute.cpp`) | Zero G-Code 36B Binary Stream (`RobotPoint`) |
| :--- | :--- | :--- |
| **Payload Structure** | Variable ASCII text string (e.g. `G1 X120.5 Y45.2 F22380`) | Fixed 36-byte packed C struct |
| **Byte Size per Point**| 35 to 55 bytes | Exactly 36 bytes |
| **Transmission Rate**| 100 - 250 points/second (parser bottleneck) | 1,000 points/second (1.0 kHz real-time) |
| **MCU Processing** | Heavy string tokenization, `atof()`, `sscanf()` | Zero parsing; direct `memcpy` into ring buffer |
| **Integrity Check** | Optional trailing checksum `*NN` | Mandatory CRC-16-CCITT on every packet |
| **Valve Synchronization**| Asynchronous `M8` / `M9` command execution | Bit-synchronous `valve_state` flag at exact waypoint |
