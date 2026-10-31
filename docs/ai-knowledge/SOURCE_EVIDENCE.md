# Source Code Evidence Index & Traceability Matrix — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Standard:** Exact File Paths, Line Ranges, Verified Symbols & Claims

---

## 1. Master Evidence Traceability Matrix

| Claim ID | Technical Claim / Finding | Exact File Path & Symbol | Line Range | Evidence Type | Verification Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `CLM-01` | CAD ingestion validates STEP AP214/AP242 B-Rep solids | `source code/GlueApplyDesktop/modules/cad_engine/src/step_reader.cpp` :: `StepReader::load_file` | L28-L75 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-02` | Volumetric centroid computed via volume & surface integrals | `source code/GlueApplyDesktop/modules/cad_engine/src/step_reader.cpp` :: `StepReader::compute_body_center` | L139-L159 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-03` | Rigid rotation applied around body centroid using `gp_Trsf` | `source code/GlueApplyDesktop/modules/cad_engine/src/step_reader.cpp` :: `StepReader::rotate_around_body_center` | L172-L196 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-04` | Working face verified planar (`GeomAbs_Plane`) with normal & axes | `source code/GlueApplyDesktop/modules/cad_engine/src/face_picker.cpp` :: `FacePicker::extract_working_face` | L22-L79 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-05` | Spatial edge filter checks plane distance within $\pm 0.05$ mm | `source code/GlueApplyDesktop/modules/cad_engine/src/spatial_filter.cpp` :: `SpatialFilter::filter_edges` | L16-L100 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-06` | Continuous toolpaths chained greedily with direction reversal | `source code/GlueApplyDesktop/modules/cad_engine/src/dispense_geometry_extractor.cpp` :: `chain_segments` | L99-L172 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-07` | HLR silhouette extracted using OpenCASCADE `HLRBRep_Algo` | `source code/GlueApplyDesktop/modules/cad_engine/src/hlr_projector.cpp` :: `HlrProjector::project` | L18-L120 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-08` | Synthetic raster rendered with anti-aliasing & Gaussian blur | `source code/GlueApplyDesktop/modules/vision_generator/src/raster_generator.cpp` :: `generate_raster` | L106-L373 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-09` | 3-level Gaussian pyramid extracts normalized unit gradients | `source code/GlueApplyDesktop/modules/vision_generator/src/template_trainer.cpp` :: `TemplateTrainer::train` | L9-L115 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-10` | Rotation-invariant coarse search on Level 2 at $3^\circ$ steps | `source code/GlueApplyDesktop/modules/matcher_engine/src/shape_matcher.cpp` :: `ShapeMatcher::match` | L121-L180 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-11` | Sub-pixel parabolic peak interpolation yields $<0.2$ px accuracy | `source code/GlueApplyDesktop/modules/matcher_engine/src/shape_matcher.cpp` & `source code/temp.py` | L245-L265 & L10-L18 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-12` | TiltRejector enforces score $\ge 0.82$ and margin safety gate | `source code/GlueApplyDesktop/modules/matcher_engine/src/tilt_rejector.cpp` :: `TiltRejector::classify` | L8-L70 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-13` | 4-frame coordinate mapping from CAD local mm to machine mm | `source code/GlueApplyDesktop/modules/shared_types/include/shared_types/coordinate_transform.hpp` | L50-L120 | Header Code | `VERIFIED_RUNTIME` |
| `CLM-14` | Planar homography matrix $H_{cam\_robot}$ calibrated via DLT | `source code/GlueApplyDesktop/modules/motion_dispatcher/src/coordinate_mapper.cpp` :: `calibrate_cam_robot` | L62-L85 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-15` | RS-274 G-code generated with Early Valve Shutoff ($\Delta L$) | `source code/GlueApplyDesktop/modules/motion_dispatcher/src/gcode_generator.cpp` :: `emit_path_with_valve_compensation` | L148-L176 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-16` | G-code generation validates machine physical workspace envelope | `source code/GlueApplyDesktop/modules/motion_dispatcher/src/gcode_generator.cpp` :: `validate_safety` | L10-L55 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-17` | Standalone Job Package exported as `.json`, `.dxf`, and `.png` | `source code/GlueApplyDesktop/modules/shared_types/src/job_config.cpp` :: `JobPackage::export_package` | L260-L350 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-18` | Desktop GUI bootstraps Qt6 dark theme & loads default STEP | `source code/GlueApplyDesktop/app/main.cpp` :: `main` | L7-L289 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-19` | Conveyor drift compensated at $-4.2$ px/frame in tracking loop | `source code/testhalcon/test.py` :: `GlueDispenserSimulation::update_tracker` | L560-L605 | Python Code | `VERIFIED_RUNTIME` |
| `CLM-20` | Nozzle FSM coordinates single nozzle with Right-to-Left priority | `source code/testhalcon/test.py` :: `GlueDispenserSimulation::step_nozzle` | L640-L688 | Python Code | `VERIFIED_RUNTIME` |
| `CLM-21` | Win32 serial client streams G-code at 250000 baud with `M302 S0` | `source code/Marlin-2.1.2.5/GcodeExecute.cpp` :: `GcodeExecutor::connect` | L351-L373 | Source Code | `VERIFIED_RUNTIME` |
| `CLM-22` | Marlin motherboard configured for RAMPS 1.4 / MKS Gen L V1.0 | `source code/Marlin-2.1.2.5/Marlin/Configuration.h` | L134 | Header Config | `VERIFIED_STATIC` |
| `CLM-23` | Axis step resolution configured for 80 steps/mm on X & Y | `source code/Marlin-2.1.2.5/Marlin/Configuration.h` | L743 | Header Config | `VERIFIED_STATIC` |
| `CLM-24` | Automated test suite contains 31 passing GoogleTest unit tests | `source code/GlueApplyDesktop/tests/test_cad_engine.cpp` | Full files | Test Code | `VERIFIED_RUNTIME` |
| `CLM-25` | 2-level IP54 electrical enclosure generated via build123d | `Cad/Electrical cabinet/build_enclosure.py` | L1-L478 | Python CAD | `VERIFIED_STATIC` |
