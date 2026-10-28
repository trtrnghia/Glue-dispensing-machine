#include "motion_dispatcher/gcode_generator.hpp"
#include "shared_types/error_types.hpp"
#include "shared_types/logger.hpp"
#include <iomanip>
#include <sstream>
#include <cmath>

namespace glue {

void GcodeGenerator::validate_safety(const std::vector<DispensePath>& robot_paths) const {
    std::string err;
    if (!config_.validate(err)) {
        throw InvalidMotionConfigError(err);
    }

    if (robot_paths.empty()) {
        throw InvalidShapeError("No dispense paths provided to G-code generator");
    }

    // Check Z heights in machine envelope
    if (config_.z_safe < config_.z_min || config_.z_safe > config_.z_max) {
        throw WorkspaceViolationError("Z_safe (" + std::to_string(config_.z_safe) + 
                                      ") exceeds workspace Z limits [" + 
                                      std::to_string(config_.z_min) + ", " + 
                                      std::to_string(config_.z_max) + "]");
    }
    if (config_.z_work < config_.z_min || config_.z_work > config_.z_max) {
        throw WorkspaceViolationError("Z_work (" + std::to_string(config_.z_work) + 
                                      ") exceeds workspace Z limits [" + 
                                      std::to_string(config_.z_min) + ", " + 
                                      std::to_string(config_.z_max) + "]");
    }

    // Validate path coordinates
    for (const auto& path : robot_paths) {
        for (const auto& seg : path.segments) {
            auto check_pt = [&](const Point3D& pt) {
                if (!pt.is_valid()) {
                    throw InvalidShapeError("NaN or infinite coordinate detected in path " + path.id);
                }
                if (!config_.is_in_workspace(pt.x, pt.y, config_.z_work)) {
                    std::stringstream ss;
                    ss << "Point (" << std::fixed << std::setprecision(3) << pt.x << ", " << pt.y 
                       << ") exceeds machine workspace limits [X: " << config_.x_min << ".." << config_.x_max
                       << ", Y: " << config_.y_min << ".." << config_.y_max << "]";
                    throw WorkspaceViolationError(ss.str());
                }
            };

            if (!seg.samples.empty()) {
                for (const auto& pt : seg.samples) {
                    check_pt(pt);
                }
            } else {
                check_pt(seg.start);
                check_pt(seg.end);
            }
        }
    }
}

std::string GcodeGenerator::generate_gcode(const std::vector<DispensePath>& robot_paths,
                                           GcodeStats& out_stats) const {
    validate_safety(robot_paths);

    out_stats = GcodeStats();

    std::stringstream ss;
    ss << std::fixed << std::setprecision(3);

    // Header
    ss << "; ==========================================\n";
    ss << "; 3D STEP Dispensing Viewer - RS-274 G-Code\n";
    ss << "; Mode: Vision-Guided Machine Dispensing\n";
    ss << "; Coordinate Frame: Machine XYZ (mm)\n";
    ss << "; Feed Rate: " << config_.feed_rate << " mm/min\n";
    ss << "; Rapid Traverse: " << config_.rapid_feed << " mm/min\n";
    ss << "; Z Safe: " << config_.z_safe << " mm | Z Work: " << config_.z_work << " mm\n";
    ss << "; Valve Off Advance Delta L: " << config_.valve_close_advance_mm << " mm\n";
    ss << "; ==========================================\n\n";

    ss << "G21 ; Set units to millimeters\n";
    ss << "G90 ; Set absolute positioning\n";
    ss << "M9  ; Ensure valve closed initially\n";
    ss << "G0 Z" << config_.z_safe << " F" << config_.rapid_feed << " ; Retract to safe height\n\n";
    out_stats.line_count += 4;

    for (const auto& path : robot_paths) {
        emit_path_with_valve_compensation(ss, path, out_stats);
    }

    // Program End
    ss << "; End of Dispensing Sequence\n";
    ss << "M9 ; Ensure valve is closed\n";
    ss << "G0 Z" << config_.z_safe << " F" << config_.rapid_feed << " ; Safe retract\n";
    ss << "M2 ; Program End\n";
    out_stats.line_count += 3;

    // Estimate duration
    double rapid_time_sec = (out_stats.total_rapid_distance_mm / config_.rapid_feed) * 60.0;
    double dispense_time_sec = (out_stats.total_dispense_distance_mm / config_.feed_rate) * 60.0;
    double dwell_time_sec = out_stats.valve_cycles * (config_.valve_open_delay_ms + config_.valve_close_delay_ms) / 1000.0;
    out_stats.estimated_duration_sec = rapid_time_sec + dispense_time_sec + dwell_time_sec;

    GLUE_LOG_INFO("GcodeGenerator", "G-code generation complete. Total lines: " + 
                  std::to_string(out_stats.line_count) + 
                  ", Dispense dist: " + std::to_string(out_stats.total_dispense_distance_mm) + " mm" +
                  ", Valve cycles: " + std::to_string(out_stats.valve_cycles));

    return ss.str();
}

void GcodeGenerator::emit_path_with_valve_compensation(std::stringstream& ss,
                                                       const DispensePath& path,
                                                       GcodeStats& stats) const {
    auto pts = path.to_polyline_3d();
    if (pts.size() < 2) return;

    stats.valve_cycles++;
    double feed = (path.feed_rate_override > 0.0) ? path.feed_rate_override : config_.feed_rate;

    // 1. Calculate cumulative arc length along path
    std::vector<double> cum_dist(pts.size(), 0.0);
    for (size_t i = 1; i < pts.size(); ++i) {
        cum_dist[i] = cum_dist[i - 1] + pts[i - 1].distance_to(pts[i]);
    }
    double total_len = cum_dist.back();
    stats.total_dispense_distance_mm += total_len;

    ss << "; --- Begin Dispense Path: " << path.id << " (Length: " << total_len << " mm) ---\n";

    // 2. Rapid traverse to start position at safe height
    ss << "G0 X" << pts[0].x << " Y" << pts[0].y << " F" << config_.rapid_feed << "\n";
    stats.line_count++;

    // 3. Plunge to working height
    ss << "G0 Z" << config_.z_work << "\n";
    stats.line_count++;

    // 4. Open valve and dwell
    ss << "M8 ; Valve ON\n";
    stats.line_count++;
    if (config_.valve_open_delay_ms > 0) {
        ss << "G4 P" << config_.valve_open_delay_ms << " ; Open delay\n";
        stats.line_count++;
    }

    // 5. Calculate shutoff distance threshold
    double shutoff_dist = std::max(0.0, total_len - config_.valve_close_advance_mm);
    bool valve_closed = false;

    // 6. Dispense along segments
    for (size_t i = 1; i < pts.size(); ++i) {
        double d_prev = cum_dist[i - 1];
        double d_curr = cum_dist[i];

        if (!valve_closed && shutoff_dist <= d_curr) {
            // Shutoff occurs within this segment
            if (shutoff_dist > d_prev && (d_curr - d_prev) > 1e-4) {
                double frac = (shutoff_dist - d_prev) / (d_curr - d_prev);
                Point3D p_shutoff = pts[i - 1] + (pts[i] - pts[i - 1]) * frac;
                ss << "G1 X" << p_shutoff.x << " Y" << p_shutoff.y << " F" << feed << "\n";
                stats.line_count++;
            }
            ss << "M9 ; Valve OFF (Early shutoff Delta L = " << config_.valve_close_advance_mm << " mm)\n";
            stats.line_count++;
            valve_closed = true;

            // Complete movement to segment endpoint
            ss << "G1 X" << pts[i].x << " Y" << pts[i].y << " F" << feed << "\n";
            stats.line_count++;
        } else {
            ss << "G1 X" << pts[i].x << " Y" << pts[i].y << " F" << feed << "\n";
            stats.line_count++;
        }
    }

    if (!valve_closed) {
        ss << "M9 ; Valve OFF\n";
        stats.line_count++;
    }

    if (config_.valve_close_delay_ms > 0) {
        ss << "G4 P" << config_.valve_close_delay_ms << " ; Close delay\n";
        stats.line_count++;
    }

    // 7. Retract to safe height
    ss << "G0 Z" << config_.z_safe << " F" << config_.rapid_feed << "\n\n";
    stats.line_count++;
}

} // namespace glue

