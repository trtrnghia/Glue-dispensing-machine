# Build & Installation Guide

## 1. Prerequisites & Toolchain

The project targets modern standard C++20 and cross-platform build environments.

### Required Software & Libraries
| Component | Minimum Version | Verified Version | Description |
| :--- | :--- | :--- | :--- |
| **C++ Compiler** | C++20 (GCC 12+, Clang 15+, MSVC 2022) | GCC 16.1.0 (UCRT64) | Core compilation |
| **CMake** | >= 3.22 | 4.3.2 | Build system configuration |
| **Ninja** | >= 1.10 | 1.13.2 | Build tool |
| **OpenCASCADE (OCCT)** | >= 7.6.0 | 7.9.3 | B-Rep CAD modeling, STEP reader, HLR |
| **OpenCV** | >= 4.5.0 | 4.13.0 | Vision processing, filtering, warping |
| **Qt6** | >= 6.2.0 | 6.11.0 | GUI widgets, OpenGL viewport integration |
| **nlohmann_json** | >= 3.10.0 | 3.12.0 | Header-only JSON serialization |
| **GoogleTest** | >= 1.11.0 | 1.17.0 | Automated unit and integration testing |

---

## 2. Environment Setup (Windows MSYS2 UCRT64)

The recommended Windows environment is MSYS2 UCRT64.

1. Open **MSYS2 UCRT64** terminal.
2. Install packages:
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

## 3. Configuring & Compiling

### In PowerShell:
```powershell
# Set UCRT64 toolchain in PATH
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;" + $env:PATH

# Source & build paths
$src = "G:\My Drive\Project\GLUE01\source code\GlueApplyDesktop"
$build = "$env:LOCALAPPDATA\Temp\glue_build"   # Fast local NTFS build directory

# Configure with CMake and Ninja
cmake -S "$src" -B "$build" -G "Ninja" `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_CXX_COMPILER="C:/msys64/ucrt64/bin/g++.exe" `
    -DCMAKE_C_COMPILER="C:/msys64/ucrt64/bin/gcc.exe"

# Build all targets
ninja -C "$build"
```

---

## 4. Running Automated Tests

Run the complete GoogleTest suite (26 tests across CAD engine, body rotation, vision generator, shape matcher, coordinate mapper, G-code generator, and end-to-end integration):

```powershell
& "$build\tests\glue_tests.exe"
```

To run a specific test suite or test filter:
```powershell
& "$build\tests\glue_tests.exe" --gtest_filter="CadEngineTest.Rotate*"
& "$build\tests\glue_tests.exe" --gtest_filter="EndToEndIntegrationTest*"
& "$build\tests\glue_tests.exe" --gtest_filter="VisionMatcherTest*"
```

---

## 5. Running Standalone Sample Runner

The sample runner executes the full end-to-end pipeline on `resources/TOP_LID.step`, generates a sample Job Package, matches a simulated camera workpiece, and synthesizes `examples/sample.gcode`:

```powershell
& "$build\examples\glue_sample_runner.exe"
```

Outputs generated:
- `examples/sample_job_package/job_config.json`
- `examples/sample_job_package/template_model.png`
- `examples/sample_job_package/preview.png`
- `examples/sample_job_package/README.txt`
- `examples/sample_job_package/dispense_path.json`
- `examples/sample.gcode`

---

## 6. Launching Desktop Application

```powershell
& "$build\app\GlueApplyDesktop.exe"
```
The GUI displays:
- **CAD 3D Viewport**: Native OpenCASCADE 3D OpenGL viewer with mouse orbit/pan/zoom, body center marker trihedron, and planar face picking.
- **Vision HUD**: 2D camera viewport with live detection HUD overlays (bounding box, coordinate axes, match score bar, status badge).
- **Control Tabs**:
  - `Job & CAD`: STEP import, body rotation around center ($X, Y, Z$ by $\pm 90^\circ$ or custom angle, reset orientation), face picker, edge filtering, job package export.
  - `Vision Setup`: Template rasterization, pyramid trainer, camera capture simulator.
  - `Motion & G-Code`: Homography calibration, workspace limits, G-code generation with early shutoff ($\Delta L$), syntax highlighter.
