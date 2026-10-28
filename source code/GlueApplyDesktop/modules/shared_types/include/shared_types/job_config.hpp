#pragma once

#include "geometry_types.hpp"
#include "working_face.hpp"
#include "vision_types.hpp"
#include "motion_types.hpp"
#include "dispense_path.hpp"
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace glue {

struct JobConfig {
    std::string schema_version = "1.0";

    // Job metadata
    std::string job_name = "dispense_job";
    std::string units = "mm";

    // CAD information
    std::string cad_source_file;
    WorkingFace working_face;

    // Vision settings
    VisionConfig vision;

    // Camera calibration
    CameraCalibration camera;

    // Motion settings
    MotionConfig motion;

    // Dispensing paths (in CAD local coordinate system mm)
    std::vector<DispensePath> dispense_paths;

    // Validation
    bool validate(std::string& err) const;

    // JSON serialization / deserialization
    nlohmann::json to_json() const;
    static JobConfig from_json(const nlohmann::json& j);

    bool save_to_file(const std::string& filepath, std::string& err) const;
    static bool load_from_file(const std::string& filepath, JobConfig& out_cfg, std::string& err);
};

struct JobPackage {
    JobConfig config;
    cv::Mat template_model_image;
    cv::Mat preview_image;

    bool export_package(const std::string& output_dir, std::string& err) const;
    static bool import_package(const std::string& input_dir, JobPackage& out_pkg, std::string& err);
};

} // namespace glue
