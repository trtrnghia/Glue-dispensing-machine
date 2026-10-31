# Build, Execution & Debugging Guide — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `GlueApplyDesktop/docs/build.md`, `GlueApplyDesktop/CMakeLists.txt`, `Marlin-2.1.2.5/platformio.ini`

---

## 1. Toolchain & Prerequisites Setup (Windows MSYS2 UCRT64)

The primary compilation toolchain for `GlueApplyDesktop` is **MSYS2 UCRT64** (Universal C Runtime, modern GCC/Clang with standard C++20 support).

### 1.1 Package Installation
Open the **MSYS2 UCRT64** terminal and install required native packages:
```bash
pacman -S --needed \
    mingw-w64-ucrt-x86_64-gcc \
    mingw-w64-ucrt-x86_64-cmake \
    mingw-w64-ucrt-x86_64-ninja \
    mingw-w64-ucrt-x86_64-opencascade \
    mingw-w64-ucrt-x86_64-opencv \
    mingw-w64-ucrt-x86_64-qt6-base \
    mingw-w64-ucrt-x86_64-nlohmann-json \
    mingw-w64-ucrt-x86_64-gtest
```

---

## 2. Compiling `GlueApplyDesktop`

Execute the following commands in **Windows PowerShell**:

```powershell
# 1. Add UCRT64 binaries to session PATH
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;" + $env:PATH

# 2. Define source and local build paths
$src = "G:\My Drive\Project\GLUE01\source code\GlueApplyDesktop"
$build = "$env:LOCALAPPDATA\Temp\glue_build"   # Fast local NTFS build directory

# 3. Configure CMake with Ninja generator
cmake -S "$src" -B "$build" -G "Ninja" `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_CXX_COMPILER="C:/msys64/ucrt64/bin/g++.exe" `
    -DCMAKE_C_COMPILER="C:/msys64/ucrt64/bin/gcc.exe"

# 4. Compile all targets in parallel
ninja -C "$build"
```

---

## 3. Running Automated Tests

Run the comprehensive 31-test GoogleTest suite:
```powershell
& "$build\tests\glue_tests.exe"
```
Expected output:
```text
[==========] 31 tests from 5 test suites ran. (1420 ms total)
[  PASSED  ] 31 tests.
```

To run individual targeted test suites:
```powershell
# Run only CAD engine tests
& "$build\tests\glue_tests.exe" --gtest_filter="CadEngineTest.*"

# Run only Shape Matcher & Safety Interlock tests
& "$build\tests\glue_tests.exe" --gtest_filter="VisionMatcherTest.*"

# Run only End-to-End integration tests
& "$build\tests\glue_tests.exe" --gtest_filter="EndToEndIntegrationTest.*"
```

---

## 4. Running the Standalone Sample Runner

Executes the full pipeline headlessly on `resources/TOP_LID.step` and synthesizes sample G-code:
```powershell
& "$build\examples\glue_sample_runner.exe"
```
Generated artifacts will be placed in `examples/sample_job_package/` and `examples/sample.gcode`.

---

## 5. Launching the Desktop Application

Launch the full interactive Qt6 GUI:
```powershell
& "$build\app\GlueApplyDesktop.exe"
```
Or directly using precompiled binaries:
```powershell
& "G:\My Drive\Project\GLUE01\source code\GlueApplyDesktop\bin\GlueApplyDesktop.exe"
```

---

## 6. Running the Real-Time Conveyor Simulation (`test.py`)

Run the standalone OpenCV/NumPy tracking simulation on the benchmark video:
```powershell
cd "G:\My Drive\Project\GLUE01\source code\testhalcon"

# Interactive GUI window mode
python test.py

# Headless batch mode for automated testing (processes first 150 frames)
python test.py --headless --max-frames 150
```

---

## 7. Running the Win32 Serial G-Code Streamer (`GcodeExecute.exe`)

Stream a generated G-code program directly to the MKS Gen L / Marlin controller:
```powershell
cd "G:\My Drive\Project\GLUE01\source code\Marlin-2.1.2.5"

# Auto-probe available COM ports
.\GcodeExecute.exe --list-ports

# Stream G-code file to controller on COM3 @ 250000 baud
.\GcodeExecute.exe --port COM3 --baud 250000 --file "..\GlueApplyDesktop\examples\sample.gcode"

# Stream via UNIX pipe from Python path planner
python ..\testhalcon\test.py --pipe | .\GcodeExecute.exe --port COM3 --baud 250000 --stdin
```

---

## 8. Common Troubleshooting & Error Remediation

| Issue / Error Symptom | Root Cause | Verified Remediation |
| :--- | :--- | :--- |
| `The code execution cannot proceed because libTKSTEP.dll was not found` | MSYS2 UCRT64 DLLs missing from system `PATH` | Prepend `C:\msys64\ucrt64\bin` to environment variable `$env:PATH`. |
| `echo: cold extrusion prevented` in Marlin serial log | Marlin firmware blocks extrusion moves below `EXTRUDE_MINTEMP` | Send `M302 S0` command immediately upon connecting to disable cold extrusion checks. |
| `Failed to open COMx. Check USB connection or driver` | COM port in use by another program (e.g. Cura, Pronterface) | Close competing serial monitors. Verify port exists via `[System.IO.Ports.SerialPort]::getportnames()`. |
| `MatchRejectedError: Workpiece match score below safety threshold` | Workpiece tilted out-of-plane, occluded, or optical focus drifted | Inspect workpiece planar mounting. Verify camera lighting and optical focus. Ensure match score exceeds $0.82$. |
| `WorkspaceViolationError: Toolpath point outside physical machine limits` | CAD origin or homography matrix offset outside machine bounds | Verify CAD working face origin $C_{face}$ and check calibration homography matrix in `job_config.json`. |
