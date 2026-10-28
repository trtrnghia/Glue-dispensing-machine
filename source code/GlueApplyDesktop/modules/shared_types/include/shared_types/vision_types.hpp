#pragma once

#include <vector>
#include <string>
#include <opencv2/core.hpp>
#include <nlohmann/json.hpp>

namespace glue {

struct TemplateFeature {
    int dx = 0;             // Pixel offset from template center u
    int dy = 0;             // Pixel offset from template center v
    double nx = 0.0;        // Normalized gradient direction X (cos)
    double ny = 0.0;        // Normalized gradient direction Y (sin)
    double weight = 1.0;    // Magnitude or feature importance
};

struct TemplatePyramidLevel {
    int level = 0;
    double scale = 1.0;
    int width = 0;
    int height = 0;
    std::vector<TemplateFeature> features;
};

struct VisionTemplate {
    int width = 0;
    int height = 0;
    double center_u = 0.0;          // Reference center pixel u (matches C_face)
    double center_v = 0.0;          // Reference center pixel v (matches C_face)
    double pixels_per_mm = 5.0;     // Scale factor k
    int padding_px = 40;            // Margin padding around geometry
    
    // Bounds of CAD geometry in local mm that was rasterized
    double cad_min_x = 0.0;
    double cad_max_x = 0.0;
    double cad_min_y = 0.0;
    double cad_max_y = 0.0;

    std::vector<TemplatePyramidLevel> levels;
    cv::Mat model_image;            // Rendered raster template for matching (CV_8UC1)
    cv::Mat preview_image;          // Annotated color verification image with paths (CV_8UC3)

    nlohmann::json to_json() const {
        using nlohmann::json;
        json j;
        j["format"] = "vision_template/v1";
        j["width"] = width;
        j["height"] = height;
        j["center_u"] = std::round(center_u * 100.0) / 100.0;
        j["center_v"] = std::round(center_v * 100.0) / 100.0;
        j["pixels_per_mm"] = pixels_per_mm;
        j["padding_px"] = padding_px;
        j["cad_bounds"] = {
            {"min_x", std::round(cad_min_x * 100.0) / 100.0},
            {"max_x", std::round(cad_max_x * 100.0) / 100.0},
            {"min_y", std::round(cad_min_y * 100.0) / 100.0},
            {"max_y", std::round(cad_max_y * 100.0) / 100.0}
        };

        json j_levels = json::array();
        for (const auto& lvl : levels) {
            json feats = json::array();
            for (const auto& f : lvl.features) {
                feats.push_back({
                    {"dx", f.dx},
                    {"dy", f.dy},
                    {"nx", std::round(f.nx * 1000.0) / 1000.0},
                    {"ny", std::round(f.ny * 1000.0) / 1000.0},
                    {"weight", std::round(f.weight * 100.0) / 100.0}
                });
            }
            j_levels.push_back({
                {"level", lvl.level},
                {"scale", lvl.scale},
                {"width", lvl.width},
                {"height", lvl.height},
                {"feature_count", lvl.features.size()},
                {"features", std::move(feats)}
            });
        }
        j["pyramid_levels"] = std::move(j_levels);
        return j;
    }
};

struct MatchResult {
    bool valid = false;
    double score = 0.0;
    double u_px = 0.0;              // Estimated center u in image coords
    double v_px = 0.0;              // Estimated center v in image coords
    double theta_deg = 0.0;         // Estimated rotation in degrees
    double scale = 1.0;             // Estimated scale
    double match_time_ms = 0.0;     // Runtime benchmark
    std::string status_message = "NOT_RUN";

    std::string to_string() const {
        char buf[256];
        snprintf(buf, sizeof(buf), 
                 "Valid: %s | Score: %.4f | Pose: (u=%.2f, v=%.2f, theta=%.2f deg) | Time: %.2f ms | Status: %s",
                 valid ? "YES" : "NO", score, u_px, v_px, theta_deg, match_time_ms, status_message.c_str());
        return std::string(buf);
    }
};

struct CameraCalibration {
    double pixels_per_mm = 5.0;
    cv::Mat H_cam_robot;

    CameraCalibration() {
        H_cam_robot = cv::Mat::eye(3, 3, CV_64F);
        H_cam_robot.at<double>(0, 0) = 1.0 / 5.0;
        H_cam_robot.at<double>(1, 1) = 1.0 / 5.0;
    }
};

struct VisionConfig {
    double pixels_per_mm = 5.0;
    int padding_px = 40;
    int pyramid_levels = 3;
    double angle_min_deg = 0.0;
    double angle_max_deg = 360.0;
    double angle_step_coarse_deg = 3.0;
    double angle_step_fine_deg = 0.5;
    double match_score_threshold = 0.82;
    int line_thickness_px = 1;
    double gaussian_sigma = 0.0;
    bool canny_skeleton_1px = true;
};

} // namespace glue
