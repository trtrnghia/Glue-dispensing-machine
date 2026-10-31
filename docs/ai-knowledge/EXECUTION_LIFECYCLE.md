# Execution Lifecycle & Runtime Processes — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `GlueApplyDesktop/app/main.cpp`, `main_window.cpp`, `testhalcon/test.py`, `Marlin-2.1.2.5/GcodeExecute.cpp`

---

## 1. Overview of Execution Lifecycles

The GLUE01 system comprises four distinct runtime processes, each operating under specific timing, threading, and lifecycle constraints:
1. **Desktop GUI Application (`GlueApplyDesktop`)**: Event-driven Qt6 GUI with native OpenCASCADE OpenGL 3D rendering.
2. **Real-Time Vision & Tracking Simulation (`testhalcon/test.py`)**: Frame-by-frame pipeline processing video streams (30 FPS, ~33.3 ms per frame budget).
3. **Win32 Serial Motion Streaming Controller (`GcodeExecute.cpp`)**: High-speed, ping-pong UART streaming client communicating with the MCU.
4. **Embedded Motion Controller Firmware (`Marlin-2.1.2.5`)**: Real-time interrupt-driven stepper pulse generation on an ATmega2560 microcontroller.

---

## 2. Desktop GUI Application Lifecycle (`GlueApplyDesktop`)

### 2.1 Startup & Initialization Sequence
When `GlueApplyDesktop.exe` is launched, execution proceeds through the following deterministic sequence:

```mermaid
sequenceDiagram
    autonumber
    participant Main as main() [main.cpp]
    participant App as QApplication
    participant Win as MainWindow [main_window.cpp]
    participant Reader as StepReader [step_reader.cpp]
    participant Viewer as CadViewer [cad_viewer.cpp]

    Main->>App: Initialize QApplication(argc, argv)
    Main->>App: Set Fusion style & Dark Theme Stylesheet
    Main->>Win: Instantiate MainWindow()
    Win->>Win: setup_ui() (Create CadViewer, Sidebar, Docks, Statusbar)
    Win->>Viewer: Initialize OCCT Graphic3d_GraphicDriver & OpenGl_Context
    Main->>Win: show()
    Main->>Win: Check default model ("resources/TOP_LID.step")
    alt Default Model Exists
        Main->>Win: load_step_file(filepath)
        Win->>Reader: load_file(filepath)
        Reader->>Reader: STEPControl_Reader::ReadFile() & TransferRoots()
        Reader->>Reader: rebuild() -> extract_entities()
        Reader->>Reader: compute_bounding_box() & compute_body_center()
        Reader-->>Win: Return true (Faces, Edges, Body Centroid ready)
        Win->>Viewer: set_shape(shape, body_center)
        Win->>Win: emit onProjectionChanged(StdView::Top)
    end
    Main->>App: exec() (Enter Qt Event Loop)
```

1. **`main()` Entry (`app/main.cpp:7-289`)**:
   - Initializes `QApplication`.
   - Injects the dark industrial stylesheet (background `#0B0F19`, accent `#38BDF8`).
   - Instantiates `glue::MainWindow window`.
   - Probes command line arguments or default locations (`resources/TOP_LID.step`, `../resources/TOP_LID.step`).
   - Calls `window.load_step_file(...)` if a valid model is found.
   - Enters `app.exec()`.

2. **CAD Ingestion & Centroid Computation (`cad_engine/src/step_reader.cpp:28-159`)**:
   - `STEPControl_Reader::ReadFile()` parses AP214/AP242 STEP geometry.
   - `extract_entities()` maps all `TopoDS_Solid`, `TopoDS_Face`, and `TopoDS_Edge` entities using `TopExp::MapShapes`.
   - `compute_body_center()` executes `BRepGProp::VolumeProperties()` to compute the volumetric center of mass. If mass $< 10^{-4}$, falls back to `BRepGProp::SurfaceProperties()`, and finally to bounding box midpoint.

3. **Face Selection & Working Plane Isolation (`app/main_window.cpp` & `cad_engine/src/face_picker.cpp`)**:
   - Operator clicks a face in the 3D viewport or selects an orthographic view (`StdView::Top`, `StdView::Bottom`, etc.).
   - `FacePicker::extract_working_face()` checks planarity (`GeomAbs_Plane`), derives outward normal vector $\hat{\mathbf{n}}$, and calculates orthonormal in-plane axes $(\hat{\mathbf{x}}_{local}, \hat{\mathbf{y}}_{local})$.

4. **Shutdown & Cleanup**:
   - `MainWindow::~MainWindow()` terminates active background threads, releases OpenCASCADE interactive contexts (`AIS_InteractiveContext`), flushes log streams, and saves user window state.

---

## 3. Real-Time Vision & Conveyor Tracking Lifecycle (`testhalcon/test.py`)

The real-time computer vision engine runs a continuous 30 FPS processing loop:

```mermaid
sequenceDiagram
    autonumber
    participant CLI as test.py Boot
    participant Engine as HalconEngineSim
    participant Disp as GlueDispenserSimulation
    participant Vid as cv2.VideoCapture (1080p)
    participant HUD as render_hud()

    CLI->>Engine: read_contour_xld_dxf(DXF_FILE)
    CLI->>CLI: load_glue_paths(GLUE_PATHS_FILE)
    CLI->>Engine: create_scaled_shape_model_xld(contours, scale_range=[0.70, 1.20])
    CLI->>Disp: Instantiate GlueDispenserSimulation(glue_paths)
    CLI->>Vid: Open video conveyor_workpiece_inspection.mp4
    
    loop Every Video Frame (33.3 ms)
        Vid->>CLI: Read next BGR frame
        CLI->>Engine: find_scaled_shape_model(pyrDown(frame), coarse_cand -> fine subpixel)
        Engine-->>CLI: Return matches (row, col, angle, scale, score)
        CLI->>Disp: update_tracker(col, row, scale, angle)
        Note over Disp: Compensate belt drift (-4.2 px/frame)<br/>Purge out-of-bound parts (cx < 40 px)
        CLI->>Disp: step_nozzle()
        Note over Disp: FSM: IDLE -> TRAVELING (G0) -> DISPENSING (G1) -> COMPLETED
        CLI->>HUD: render_hud(canvas, current_fps, frame_idx)
        HUD-->>CLI: Overlay cards, nozzle marker, dispensed green paths
        CLI->>CLI: Write output video / imshow()
    end
```

### 3.1 State Machine Transitions (`GlueDispenserSimulation::step_nozzle`)
The single dispensing nozzle FSM transitions across 4 discrete states (`testhalcon/test.py:640-688`):
1. **`IDLE`**:
   - Condition: No active workpiece assigned (`active_wp is None`).
   - Action: Filters candidates with `status == "PENDING"`, `cx > 350 px`, and `is_visible == True`.
   - Transition: Sorts pending workpieces by `cx` descending (Right-to-Left priority). Selects candidate with largest `cx`. Sets `state = "TRAVELING"`.
2. **`TRAVELING`**:
   - Action: Traverses rapidly toward the target start point: $(u_{target}, v_{target}) = 	ext{path}[0]$ with step size $\Delta s_{travel} = (v_{travel} \cdot k) / 	ext{FPS} pprox 25.7$ px/frame. Dispense valve is strictly **OFF**.
   - Transition: When Euclidean distance $d \le \Delta s_{travel}$, nozzle snaps to start point, sets `active_wp.status = "DISPENSING"`, and sets `state = "DISPENSING"`.
3. **`DISPENSING`**:
   - Action: Dispense valve is **ON**. Nozzle interpolates along the 70 toolpath points at rate $\Delta p = 70 / 24 pprox 2.92$ points/frame.
   - Kinematic synthesis: Nozzle position is computed from workpiece center plus rotated CAD offset: $(u, v) = (cx + s(x_{cad}\cos	heta - y_{cad}\sin	heta), cy + s(x_{cad}\sin	heta + y_{cad}\cos	heta))$.
   - Transition: When point progress index reaches $70$, marks `active_wp.status = "COMPLETED"`, increments `completed_count`, releases `active_wp = None`, and sets `state = "IDLE"`.
4. **Emergency Boundary Purge**:
   - If at any point the active workpiece drifts beyond $cx < 200$ or misses detection for $\ge 3$ consecutive frames, the active job is instantly aborted and state reverts to `IDLE`.

---

## 4. Win32 Serial G-Code Streaming Lifecycle (`GcodeExecute.cpp`)

```mermaid
sequenceDiagram
    autonumber
    participant Host as GcodeExecute.exe
    participant Driver as Win32Serial (COM UART)
    participant MCU as MKS Gen L (Marlin 2.1.2.5)

    Host->>Driver: open("COMx", 250000 baud)
    Driver->>Driver: CreateFileA() + SetupComm(16KB buffers) + DTR_CONTROL_ENABLE
    Driver->>MCU: DTR pulse triggers ATmega2560 hardware reset
    Host->>Host: Sleep 2000 ms (bootloader wait)
    Driver->>MCU: Send "

"
    Host->>Driver: drainStartup(1500 ms) (Read Marlin boot banner)
    Host->>MCU: Send "M302 S0
" (Disable cold extrusion check)
    MCU-->>Host: "ok
"
    
    loop Stream G-code File
        Host->>Host: cleanLine(raw) (Strip comments, trim, strip line numbers)
        alt Motion Command (G0, G1, G28) & pre-unlock enabled
            Host->>MCU: Send "M84
" (Unlock steppers)
            MCU-->>Host: "ok
"
        end
        Host->>MCU: Send clean command (e.g. "G1 X120.5 Y45.2 F22380
")
        Host->>Driver: readLine(response, timeout=30000ms)
        MCU-->>Host: "ok
"
    end

    Host->>MCU: Send "M84
" (Final stepper motor release)
    MCU-->>Host: "ok
"
    Host->>Driver: close() (CloseHandle)
```

---

## 5. Embedded Motion Controller Lifecycle (`Marlin-2.1.2.5`)

On the physical MKS Gen L V1.0 board:
1. **Power-On Reset / Bootloader**:
   - Arduino Mega 2560 bootloader executes, checks for STK500 flashing commands.
   - If no flash initiated within 1.5 seconds, jumps to Marlin application vector.
2. **`setup()` in `MarlinCore.cpp`**:
   - Configures serial UART 0 at 250,000 baud.
   - Initializes digital I/O pins according to `pins_RAMPS.h` / `pins_MKS_GEN_L.h`.
   - Initializes stepper timer interrupts (Timer 1) and endstop ISRs.
   - Loads kinematic parameters from EEPROM (`DEFAULT_AXIS_STEPS_PER_UNIT = {80, 80, 400, 500}`).
   - Sets cold extrusion threshold `EXTRUDE_MINTEMP = 170` (overridden at runtime by host via `M302 S0`).
3. **`loop()` in `MarlinCore.cpp`**:
   - Polls UART ring buffer, parses incoming G-code commands.
   - Injects moves into the trapezoidal acceleration motion planner buffer (`planner.cpp`).
   - High-frequency Timer 1 ISR steps X and Y driver step pins at micro-step frequencies up to 40 kHz.
   - Emits `ok
` to host serial port when a command is buffered and accepted.
