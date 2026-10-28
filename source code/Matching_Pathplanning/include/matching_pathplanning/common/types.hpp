#pragma once

#include <vector>
#include <string>
#include <cstdint>

namespace glue::common {

struct Point2D {
    double x{0.0};
    double y{0.0};
};

struct Point3D {
    double x{0.0};
    double y{0.0};
    double z{0.0};
};

struct Pose2D {
    double x{0.0};
    double y{0.0};
    double theta_deg{0.0};
    double score{0.0};
};

struct Rect2D {
    double x{0.0};
    double y{0.0};
    double width{0.0};
    double height{0.0};
};

// Dispensing waypoint with kinematic and dispensing attributes
struct DispenseWaypoint {
    Point3D position;
    double feed_rate{0.0};          // mm/min
    bool glue_valve_open{false};    // true: dispensing active, false: travel move
    double delay_ms{0.0};           // dwell / pre-flow delay
};

// Trajectory consisting of a sequence of dispensing waypoints
struct DispenseTrajectory {
    std::string trajectory_id;
    std::vector<DispenseWaypoint> waypoints;
    double total_length_mm{0.0};
    double estimated_duration_sec{0.0};
};

// Detection result of a candidate workpiece / feature
struct DetectionResult {
    bool detected{false};
    Rect2D bounding_box;
    std::vector<Point2D> contour_points;
    double confidence{0.0};
    std::string label;
};

// Result of matching the detected target to a reference model / template
struct MatchResult {
    bool matched{false};
    Pose2D pose;
    double similarity_score{0.0};
    std::string template_id;
};

} // namespace glue::common
