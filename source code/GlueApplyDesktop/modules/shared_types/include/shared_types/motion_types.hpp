#pragma once

#include <string>
#include <sstream>
#include <cmath>

namespace glue {

struct MotionConfig {
    double z_safe = 20.0;
    double z_work = 2.0;
    double feed_rate = 1200.0;
    double rapid_feed = 3000.0;
    int valve_open_delay_ms = 100;
    int valve_close_delay_ms = 50;
    double valve_close_advance_mm = 1.0;

    double x_min = 0.0;
    double x_max = 500.0;
    double y_min = 0.0;
    double y_max = 500.0;
    double z_min = -10.0;
    double z_max = 200.0;

    bool is_in_workspace(double x, double y, double z) const {
        if (std::isnan(x) || std::isnan(y) || std::isnan(z)) return false;
        if (std::isinf(x) || std::isinf(y) || std::isinf(z)) return false;
        return (x >= x_min && x <= x_max &&
                y >= y_min && y <= y_max &&
                z >= z_min && z <= z_max);
    }

    bool validate(std::string& err) const {
        if (z_work >= z_safe) {
            err = "z_work (" + std::to_string(z_work) + ") must be less than z_safe (" + std::to_string(z_safe) + ")";
            return false;
        }
        if (feed_rate <= 0.0 || feed_rate > 10000.0) {
            err = "feed_rate must be in range (0, 10000] mm/min";
            return false;
        }
        if (rapid_feed <= 0.0 || rapid_feed > 20000.0) {
            err = "rapid_feed must be in range (0, 20000] mm/min";
            return false;
        }
        if (valve_close_advance_mm < 0.0) {
            err = "valve_close_advance_mm cannot be negative";
            return false;
        }
        if (x_max <= x_min || y_max <= y_min || z_max <= z_min) {
            err = "Invalid workspace bounds (max <= min)";
            return false;
        }
        return true;
    }
};

struct GcodeStats {
    size_t line_count = 0;
    double total_dispense_distance_mm = 0.0;
    double total_rapid_distance_mm = 0.0;
    double estimated_duration_sec = 0.0;
    size_t valve_cycles = 0;
};

} // namespace glue
