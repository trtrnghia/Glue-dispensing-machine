#pragma once

#include "shared_types/geometry_types.hpp"
#include "shared_types/motion_types.hpp"
#include "shared_types/dispense_path.hpp"
#include <string>
#include <vector>

namespace glue {

class GcodeGenerator {
public:
    explicit GcodeGenerator(const MotionConfig& config = MotionConfig())
        : config_(config) {}

    void set_config(const MotionConfig& config) { config_ = config; }
    const MotionConfig& config() const { return config_; }

    // Validates paths and machine constraints before G-code emission
    // Throws WorkspaceViolationError, InvalidShapeError, or InvalidMotionConfigError on failure
    void validate_safety(const std::vector<DispensePath>& robot_paths) const;

    // Generates RS-274 compatible G-code for robot_paths (in machine coordinates)
    std::string generate_gcode(const std::vector<DispensePath>& robot_paths,
                               GcodeStats& out_stats) const;

private:
    MotionConfig config_;

    void emit_path_with_valve_compensation(std::stringstream& ss,
                                           const DispensePath& path,
                                           GcodeStats& stats) const;
};

} // namespace glue

