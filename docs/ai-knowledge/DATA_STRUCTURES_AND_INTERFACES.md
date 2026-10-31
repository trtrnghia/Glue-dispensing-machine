# Data Structures, Schemas & API Contracts — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `modules/shared_types/include/shared_types/`, `generate_datn_docx.py`

---

## 1. Geometric Primitive Types (`geometry_types.hpp`)

```cpp
namespace glue {

struct Point2D {
    double x{0.0};
    double y{0.0};
    // Helper methods: distance_to(other), approx_equals(other, tol)
};

struct Point3D {
    double x{0.0};
    double y{0.0};
    double z{0.0};
    // Helper methods: distance_to(other), operator+, operator-, operator*
};

struct Vector3D {
    double x{0.0};
    double y{0.0};
    double z{1.0};
    // Helper methods: dot(other), cross(other), length(), normalized()
};

struct Segment2D {
    Point2D start;
    Point2D end;
    double length() const;
};

struct ProjectedSegment {
    Point2D start;
    Point2D end;
    bool is_visible{true};
    bool is_silhouette{false};
};

} // namespace glue
```

---

## 2. Working Face & Planar Extraction (`working_face.hpp`)

```cpp
struct WorkingFace {
    int face_id = -1;
    bool is_planar = false;
    double area = 0.0;

    Point3D center{0.0, 0.0, 0.0};       // C_face: Local coordinate origin (0, 0, 0)
    Vector3D normal{0.0, 0.0, 1.0};      // Z_local: Planar outward unit normal
    Vector3D axis_x{1.0, 0.0, 0.0};      // X_local: Deterministic in-plane axis
    Vector3D axis_y{0.0, 1.0, 0.0};      // Y_local: Z_local x X_local

    Point2D project_to_local(const Point3D& pt_world) const;
    double distance_to_plane(const Point3D& pt_world) const;
    Point3D unproject_to_world(const Point2D& pt_local) const;
};
```

---

## 3. Vision Template & Match Result (`vision_types.hpp`)

```cpp
struct TemplateFeature {
    int dx = 0;             // Pixel offset relative to template center u
    int dy = 0;             // Pixel offset relative to template center v
    double nx = 0.0;        // Normalized gradient direction cos(phi)
    double ny = 0.0;        // Normalized gradient direction sin(phi)
    double weight = 1.0;    // Magnitude or feature importance
};

struct TemplatePyramidLevel {
    int level = 0;          // 0 = 1x, 1 = 0.5x, 2 = 0.25x
    double scale = 1.0;
    int width = 0;
    int height = 0;
    std::vector<TemplateFeature> features;
};

struct VisionTemplate {
    int width = 0;
    int height = 0;
    double center_u = 0.0;          // Reference center u corresponding to C_face (0, 0)
    double center_v = 0.0;          // Reference center v corresponding to C_face (0, 0)
    double pixels_per_mm = 5.0;     // Scale factor k
    int padding_px = 40;            // Margin padding around geometry
    
    double cad_min_x = 0.0;
    double cad_max_x = 0.0;
    double cad_min_y = 0.0;
    double cad_max_y = 0.0;

    std::vector<TemplatePyramidLevel> levels;
    cv::Mat model_image;            // Rendered raster template (CV_8UC1)
    cv::Mat preview_image;          // Annotated color verification image (CV_8UC3)

    nlohmann::json to_json() const;
};

struct MatchResult {
    bool valid = false;
    double score = 0.0;             // Similarity score [0.0, 1.0]
    double u_px = 0.0;              // Estimated center u in image coordinates
    double v_px = 0.0;              // Estimated center v in image coordinates
    double theta_deg = 0.0;         // Estimated rotation in degrees
    double scale = 1.0;             // Estimated scale
    double match_time_ms = 0.0;     // Execution duration
    std::string status_message = "NOT_RUN";
};

enum class MatchSafetyStatus {
    Valid = 0,
    InvalidScoreBelowThreshold = 1,
    InvalidPoseOutOfBounds = 2,
    InvalidNoFeatures = 3
};
```

---

## 4. Master Job Configuration Schema (`job_config.json`)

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
      "area": 899.618,
      "origin": [122.0, 0.0, 95.98],
      "normal": [1.0, 0.0, 0.0],
      "axis_x": [0.0, 1.0, 0.0],
      "axis_y": [0.0, 0.0, 1.0]
    }
  },
  "vision": {
    "pixels_per_mm": 5.0,
    "padding_px": 40,
    "pyramid_levels": 3,
    "angle_min_deg": 0.0,
    "angle_max_deg": 360.0,
    "angle_step_coarse_deg": 3.0,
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
      "x_min": 0.0, "x_max": 600.0,
      "y_min": 0.0, "y_max": 600.0,
      "z_min": -10.0, "z_max": 200.0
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
          "samples": [[10.5, -20.0, 0.0], [50.5, -20.0, 0.0]]
        }
      ]
    }
  ]
}
```

---

## 5. Zero G-Code Binary Packet Structure (`RobotPoint`)

Defined in dissertation Appendix B and C++ streaming specifications:

```cpp
#pragma pack(push, 1)
struct RobotPointPacket {
    uint64_t sequence_id;        // 8 bytes: Monotonic packet counter
    double x;                    // 8 bytes: Target X in robot machine mm (IEEE-754 float64)
    double y;                    // 8 bytes: Target Y in robot machine mm (IEEE-754 float64)
    double z;                    // 8 bytes: Target Z in robot machine mm (IEEE-754 float64)
    uint8_t move_type;           // 1 byte:  0 = Rapid (G0), 1 = Dispense (G1), 2 = Arc (G2/G3)
    uint8_t valve_state;         // 1 byte:  0 = Valve OFF (M9), 1 = Valve ON (M8)
    uint16_t dwell_ms;           // 2 bytes: Dwell timing delay (0 - 65535 ms)
    uint16_t crc16;              // 2 bytes: CRC-16-CCITT packet checksum (polynomial 0x1021)
};
#pragma pack(pop)
// Total Size: Exactly 36 bytes (Fixed, non-padded binary packet)
```
