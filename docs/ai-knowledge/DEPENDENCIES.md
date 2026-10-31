# Dependency Graph & Software Bill of Materials (SBOM) — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Primary Sources:** `GlueApplyDesktop/CMakeLists.txt`, `Marlin-2.1.2.5/platformio.ini`, `GlueApplyDesktop/docs/build.md`

---

## 1. Software Bill of Materials (SBOM)

| Dependency Name | Type | Minimum Version | Verified Version | License | Required By |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **C++ Standard Library** | Toolchain | C++20 | GCC 16.1.0 (UCRT64) | GPLv3 with Runtime Exception | All C++ targets |
| **CMake** | Build System | 3.20 | 4.3.2 | BSD-3-Clause | `GlueApplyDesktop`, `Matching_Pathplanning` |
| **Ninja** | Build Runner | 1.10 | 1.13.2 | Apache-2.0 | High-speed parallel C++ builds |
| **OpenCASCADE (OCCT)** | Native Library | 7.6.0 | 7.9.3 | LGPL-2.1 with Exception | `modules/cad_engine`, `StepReader`, `HlrProjector` |
| **OpenCV** | Native Library | 4.5.0 | 4.13.0 | Apache-2.0 | `modules/vision_generator`, `modules/matcher_engine` |
| **Qt6 (Base)** | GUI Framework | 6.2.0 | 6.11.0 | LGPL-3.0 / Commercial | `app/GlueApplyDesktop` (`Core`, `Gui`, `Widgets`, `OpenGLWidgets`) |
| **nlohmann_json** | Header-only C++ | 3.10.0 | 3.12.0 | MIT | `modules/shared_types`, `JobConfig`, `VisionTemplate` |
| **GoogleTest (GTest)** | Test Framework | 1.11.0 | 1.17.0 | BSD-3-Clause | `tests/glue_tests` (31 tests) |
| **Python 3** | Runtime | 3.10 | 3.14.0 | PSF License | `testhalcon/test.py`, `generate_datn_docx.py` |
| **NumPy** | Python Package | 1.22.0 | 1.26.4 | BSD-3-Clause | Multi-scale gradient array processing |
| **OpenCV-Python (headless)** | Python Package | 4.5.0 | 4.10.0 | Apache-2.0 | `test.py` conveyor simulation |
| **Matplotlib** | Python Package | 3.5.0 | 3.8.4 | PSF / Matplotlib | `generate_diagrams.py`, `temp.py` |
| **python-docx** | Python Package | 0.8.11 | 1.1.0 | MIT | `generate_datn_docx.py` |
| **build123d** | Python Package | 0.5.0 | 0.7.0 | Apache-2.0 | `Cad/Electrical cabinet/build_enclosure.py` |
| **Marlin Firmware** | Embedded Core | 2.1.2 | 2.1.2.5 | GPL-3.0 | MKS Gen L motion control firmware |
| **PlatformIO Core** | Build Tool | 6.0 | 6.1.15 | Apache-2.0 | Embedded AVR compilation |

---

## 2. OpenCASCADE Package Specifics (`CMakeLists.txt:21-37`)

In modern MinGW/UCRT64 builds of OpenCASCADE, CMake config files may reference optional VTK components. `GlueApplyDesktop/CMakeLists.txt` injects dummy imported interface targets to cleanly satisfy these references without requiring full VTK installation:

```cmake
set(_occt_vtk_targets
    VTK::CommonCore
    VTK::RenderingCore
    VTK::RenderingFreeType
    VTK::FiltersGeneral
    VTK::InteractionStyle
    VTK::RenderingOpenGL2
    VTK::RenderingGL2PSOpenGL2
    VTK::IOImage
    VTK::ImagingCore
)
foreach(_t ${_occt_vtk_targets})
    if (NOT TARGET ${_t})
        add_library(${_t} INTERFACE IMPORTED)
    endif()
endforeach()
```

---

## 3. Dependency Propagation & Header Boundaries

```
[shared_types]
   ├── nlohmann_json (Header only)
   └── (NO OpenCASCADE or Qt6 headers)

[cad_engine]
   ├── shared_types
   └── OpenCASCADE (TKSTEP, TKSTEPBase, TKSTEPAttr, TKSTEP209, TKTopAlgo, TKGeomBase, TKG3d, TKBRep, TKHLR)

[vision_generator]
   ├── shared_types
   └── OpenCV (opencv_core, opencv_imgproc)

[matcher_engine]
   ├── shared_types
   └── OpenCV (opencv_core, opencv_imgproc)

[motion_dispatcher]
   ├── shared_types
   └── OpenCV (opencv_core - for Homography)

[app (GlueApplyDesktop)]
   ├── all modules above
   └── Qt6 (Core, Gui, Widgets, OpenGLWidgets)
```
