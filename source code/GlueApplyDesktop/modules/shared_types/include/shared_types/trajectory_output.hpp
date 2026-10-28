#pragma once

#include "geometry_types.hpp"
#include "dispense_path.hpp"
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <nlohmann/json.hpp>

namespace glue {

struct TrajectoryPathOutput {
    std::string id = "path_01";
    double length_mm = 0.0;
    int point_count = 0;
    std::vector<Point3D> points_cad;
    std::vector<Point2D> points_local;
    std::vector<Point3D> points_robot;
};

struct TrajectoryOutput {
    std::string job_name = "dispense_job";
    std::string timestamp;
    std::string units = "mm";

    // 1. Tâm (Center)
    Point3D center{0.0, 0.0, 0.0};       // Centroid / Face center
    Point2D center_2d{0.0, 0.0};
    Point2D vision_center_px{0.0, 0.0};   // Vision detected position (u, v)

    // 2. Hướng quay (Rotation Orientation)
    double rotation_angle_deg = 0.0;     // Angle theta
    double rotation_angle_rad = 0.0;
    Vector3D normal{0.0, 0.0, 1.0};      // Projection normal
    Vector3D axis_x{1.0, 0.0, 0.0};      // Local X axis
    Vector3D axis_y{0.0, 1.0, 0.0};      // Local Y axis

    // 3. Đường Path (Dispensing Paths)
    std::vector<TrajectoryPathOutput> paths;
    int total_paths = 0;
    double total_length_mm = 0.0;
    int total_points = 0;

    nlohmann::json to_json() const {
        nlohmann::json j;
        j["job_name"] = job_name;
        j["units"] = units;
        if (!timestamp.empty()) j["timestamp"] = timestamp;

        // 1. Tâm (Center)
        j["center"] = {
            {"x", center.x},
            {"y", center.y},
            {"z", center.z}
        };
        if (vision_center_px.x != 0.0 || vision_center_px.y != 0.0) {
            j["vision_matched_center_px"] = {
                {"u", vision_center_px.x},
                {"v", vision_center_px.y}
            };
        }

        // 2. Hướng quay (Rotation Orientation)
        j["orientation"] = {
            {"rotation_angle_deg", rotation_angle_deg},
            {"rotation_angle_rad", rotation_angle_rad},
            {"normal", {{"x", normal.x}, {"y", normal.y}, {"z", normal.z}}},
            {"axis_x", {{"x", axis_x.x}, {"y", axis_x.y}, {"z", axis_x.z}}},
            {"axis_y", {{"x", axis_y.x}, {"y", axis_y.y}, {"z", axis_y.z}}}
        };

        // 3. Danh sách đường Path
        nlohmann::json j_paths = nlohmann::json::array();
        for (const auto& p : paths) {
            nlohmann::json pj;
            pj["path_id"] = p.id;
            pj["length_mm"] = p.length_mm;
            pj["point_count"] = p.point_count;

            nlohmann::json j_pts = nlohmann::json::array();
            for (const auto& pt : p.points_cad) {
                j_pts.push_back({{"x", pt.x}, {"y", pt.y}, {"z", pt.z}});
            }
            pj["points"] = j_pts;
            j_paths.push_back(pj);
        }
        j["paths"] = j_paths;

        j["summary"] = {
            {"total_paths", total_paths},
            {"total_length_mm", total_length_mm},
            {"total_points", total_points}
        };

        return j;
    }

    std::string to_formatted_string() const {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(3);
        ss << "========================================\n";
        ss << "  DISPENSING TRAJECTORY OUTPUT DATA     \n";
        ss << "========================================\n\n";

        ss << "[1. TÂM (CENTER)]\n";
        ss << "  - Tọa độ tâm (X, Y, Z): (" << center.x << ", " << center.y << ", " << center.z << ") mm\n";
        if (vision_center_px.x != 0.0 || vision_center_px.y != 0.0) {
            ss << "  - Tâm nhận diện Vision (u, v): (" << vision_center_px.x << ", " << vision_center_px.y << ") px\n";
        }
        ss << "\n";

        ss << "[2. HƯỚNG QUAY (ORIENTATION)]\n";
        ss << "  - Góc xoay (Theta): " << rotation_angle_deg << " deg (" << rotation_angle_rad << " rad)\n";
        ss << "  - Vector pháp tuyến (Normal): (" << normal.x << ", " << normal.y << ", " << normal.z << ")\n";
        ss << "  - Trục X cục bộ (Axis X): (" << axis_x.x << ", " << axis_x.y << ", " << axis_x.z << ")\n";
        ss << "  - Trục Y cục bộ (Axis Y): (" << axis_y.x << ", " << axis_y.y << ", " << axis_y.z << ")\n";
        ss << "\n";

        ss << "[3. DANH SÁCH ĐƯỜNG PATH (PATHS)]\n";
        ss << "  - Tổng số đường path: " << total_paths << "\n";
        ss << "  - Tổng chiều dài rải keo: " << total_length_mm << " mm\n";
        ss << "  - Tổng số điểm tọa độ: " << total_points << "\n\n";

        for (size_t i = 0; i < paths.size(); ++i) {
            const auto& p = paths[i];
            ss << "  --- [Path #" << (i + 1) << ": " << p.id << " | Dài: " << p.length_mm << " mm | " << p.points_cad.size() << " điểm] ---\n";
            for (size_t j = 0; j < p.points_cad.size(); ++j) {
                const auto& pt = p.points_cad[j];
                ss << "    P" << std::setw(3) << j << ": X=" << std::setw(8) << pt.x 
                   << "  Y=" << std::setw(8) << pt.y 
                   << "  Z=" << std::setw(8) << pt.z << "\n";
            }
            ss << "\n";
        }

        return ss.str();
    }
};

} // namespace glue

