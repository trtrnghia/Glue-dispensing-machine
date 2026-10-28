# Job Package Specification & JSON Schema

## 1. Directory Structure

A Job Package is a portable folder encapsulating all configuration, CAD metadata, template rasters, and toolpaths required for autonomous vision-guided execution:

```
<job_package_directory>/
├── job_config.json       # Master configuration file (parameters, paths, calibration)
├── template_model.png    # 8-bit greyscale raster template image
├── preview.png           # Colour preview overlay (CAD wireframe + toolpaths)
├── README.txt            # Human-readable summary for machine operators
└── dispense_path.json    # Standalone polyline toolpath coordinate list
```

---

## 2. JSON Schema (`job_config.json`)

```json
{
  "schema_version": "1.0",
  "job": {
    "name": "TOP_LID_SEAL_DISPENSING",
    "units": "mm"
  },
  "cad": {
    "source_file": "resources/TOP_LID.step",
    "working_face": {
      "face_id": 1,
      "area": 899.618589,
      "origin": [122.0, 0.0, 95.979888],
      "normal": [1.0, 0.0, 0.0],
      "axis_x": [0.0, 1.0, 0.0],
      "axis_y": [0.0, 0.0, 1.0]
    }
  },
  "vision": {
    "pixels_per_mm": 5.0,
    "padding_px": 30,
    "pyramid_levels": 3,
    "angle_min_deg": -15.0,
    "angle_max_deg": 15.0,
    "angle_step_coarse_deg": 2.0,
    "angle_step_fine_deg": 0.5,
    "match_score_threshold": 0.82
  },
  "camera": {
    "homography_cam_robot": [
      [0.2, 0.0, 120.0],
      [0.0, 0.2, 100.0],
      [0.0, 0.0, 1.0]
    ]
  },
  "motion": {
    "z_safe": 25.0,
    "z_work": 1.2,
    "feed_rate": 1200.0,
    "rapid_feed": 3000.0,
    "valve_open_delay_ms": 100,
    "valve_close_delay_ms": 50,
    "valve_close_advance_mm": 1.5,
    "workspace": {
      "x_min": 0.0,
      "x_max": 600.0,
      "y_min": 0.0,
      "y_max": 600.0,
      "z_min": -10.0,
      "z_max": 200.0
    }
  },
  "dispense_paths": [
    {
      "id": "path_1",
      "feed_rate_override": 0.0,
      "segments": [
        {
          "type": "Line",
          "start": [10.5, -20.0, 0.0],
          "end": [50.5, -20.0, 0.0],
          "samples": [
            [10.5, -20.0, 0.0],
            [50.5, -20.0, 0.0]
          ]
        }
      ]
    }
  ]
}
```

---

## 3. Toolpath Export (`dispense_path.json`)

For secondary CAM or analytical tools, toolpaths are exported as flat arrays of ordered 2D points:
```json
[
  {
    "id": "path_1",
    "points": [
      [10.5, -20.0],
      [50.5, -20.0],
      [50.5, 30.0]
    ]
  }
]
```

---

## 4. Import / Export API

```cpp
// Export
JobPackage pkg;
pkg.config = my_config;
pkg.template_model_image = tpl.model_image;
pkg.preview_image = preview_mat;

std::string err;
if (!pkg.export_package("path/to/exported_job", err)) {
    // Handle error
}

// Import
JobPackage loaded_pkg;
if (!JobPackage::import_package("path/to/exported_job", loaded_pkg, err)) {
    // Handle corrupt or invalid package
}
```
Validation ensures schema compliance, verifies file integrity, and parses floating-point arrays with defensive bounds checking.

