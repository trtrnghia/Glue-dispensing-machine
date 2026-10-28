#include "shared_types/job_config.hpp"
#include "shared_types/error_types.hpp"
#include <fstream>
#include <filesystem>
#include <opencv2/imgcodecs.hpp>

namespace fs = std::filesystem;

namespace glue {

bool JobConfig::validate(std::string& err) const {
    if (schema_version.empty()) {
        err = "Missing schema_version";
        return false;
    }
    if (units != "mm") {
        err = "Unsupported units: " + units + " (must be mm)";
        return false;
    }
    if (vision.pixels_per_mm <= 0.0 || vision.pixels_per_mm > 1000.0) {
        err = "Invalid pixels_per_mm (must be > 0 and <= 1000)";
        return false;
    }
    if (vision.match_score_threshold < 0.0 || vision.match_score_threshold > 1.0) {
        err = "match_score_threshold must be between 0.0 and 1.0";
        return false;
    }
    if (!motion.validate(err)) {
        return false;
    }
    if (dispense_paths.empty()) {
        err = "No dispense paths defined in job configuration";
        return false;
    }
    return true;
}

nlohmann::json JobConfig::to_json() const {
    nlohmann::json j;
    j["schema_version"] = schema_version;

    j["job"] = {
        {"name", job_name},
        {"units", units}
    };

    j["cad"] = {
        {"source_file", cad_source_file},
        {"working_face", {
            {"origin", {working_face.center.x, working_face.center.y, working_face.center.z}},
            {"normal", {working_face.normal.x, working_face.normal.y, working_face.normal.z}},
            {"axis_x", {working_face.axis_x.x, working_face.axis_x.y, working_face.axis_x.z}},
            {"axis_y", {working_face.axis_y.x, working_face.axis_y.y, working_face.axis_y.z}},
            {"area", working_face.area},
            {"face_id", working_face.face_id}
        }}
    };

    j["vision"] = {
        {"pixels_per_mm", vision.pixels_per_mm},
        {"padding_px", vision.padding_px},
        {"pyramid_levels", vision.pyramid_levels},
        {"angle_min_deg", vision.angle_min_deg},
        {"angle_max_deg", vision.angle_max_deg},
        {"angle_step_coarse_deg", vision.angle_step_coarse_deg},
        {"angle_step_fine_deg", vision.angle_step_fine_deg},
        {"match_score_threshold", vision.match_score_threshold}
    };

    std::vector<std::vector<double>> h_mat(3, std::vector<double>(3, 0.0));
    if (!camera.H_cam_robot.empty() && camera.H_cam_robot.rows == 3 && camera.H_cam_robot.cols == 3) {
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                h_mat[r][c] = camera.H_cam_robot.at<double>(r, c);
            }
        }
    }
    j["camera"] = {
        {"homography_cam_robot", h_mat}
    };

    j["motion"] = {
        {"z_safe", motion.z_safe},
        {"z_work", motion.z_work},
        {"feed_rate", motion.feed_rate},
        {"rapid_feed", motion.rapid_feed},
        {"valve_open_delay_ms", motion.valve_open_delay_ms},
        {"valve_close_delay_ms", motion.valve_close_delay_ms},
        {"valve_close_advance_mm", motion.valve_close_advance_mm},
        {"workspace", {
            {"x_min", motion.x_min}, {"x_max", motion.x_max},
            {"y_min", motion.y_min}, {"y_max", motion.y_max},
            {"z_min", motion.z_min}, {"z_max", motion.z_max}
        }}
    };

    nlohmann::json paths_arr = nlohmann::json::array();
    for (const auto& path : dispense_paths) {
        nlohmann::json pj;
        pj["id"] = path.id;
        pj["feed_rate_override"] = path.feed_rate_override;
        
        nlohmann::json pts_arr = nlohmann::json::array();
        for (const auto& pt : path.to_polyline_2d()) {
            pts_arr.push_back({pt.x, pt.y});
        }
        pj["points"] = pts_arr;
        paths_arr.push_back(pj);
    }
    j["dispense_paths"] = paths_arr;

    return j;
}

JobConfig JobConfig::from_json(const nlohmann::json& j) {
    JobConfig cfg;

    if (!j.contains("schema_version")) {
        throw JobPackageError("Missing schema_version in JSON");
    }
    cfg.schema_version = j["schema_version"].get<std::string>();

    if (j.contains("job")) {
        cfg.job_name = j["job"].value("name", "dispense_job");
        cfg.units = j["job"].value("units", "mm");
    }

    if (j.contains("cad")) {
        const auto& c = j["cad"];
        cfg.cad_source_file = c.value("source_file", "");
        if (c.contains("working_face")) {
            const auto& wf = c["working_face"];
            cfg.working_face.face_id = wf.value("face_id", -1);
            cfg.working_face.area = wf.value("area", 0.0);
            cfg.working_face.is_planar = true;

            if (wf.contains("origin") && wf["origin"].size() == 3) {
                cfg.working_face.center = {wf["origin"][0], wf["origin"][1], wf["origin"][2]};
            }
            if (wf.contains("normal") && wf["normal"].size() == 3) {
                cfg.working_face.normal = {wf["normal"][0], wf["normal"][1], wf["normal"][2]};
            }
            if (wf.contains("axis_x") && wf["axis_x"].size() == 3) {
                cfg.working_face.axis_x = {wf["axis_x"][0], wf["axis_x"][1], wf["axis_x"][2]};
            }
            if (wf.contains("axis_y") && wf["axis_y"].size() == 3) {
                cfg.working_face.axis_y = {wf["axis_y"][0], wf["axis_y"][1], wf["axis_y"][2]};
            }
        }
    }

    if (j.contains("vision")) {
        const auto& v = j["vision"];
        cfg.vision.pixels_per_mm = v.value("pixels_per_mm", 5.0);
        cfg.vision.padding_px = v.value("padding_px", 40);
        cfg.vision.pyramid_levels = v.value("pyramid_levels", 3);
        cfg.vision.angle_min_deg = v.value("angle_min_deg", 0.0);
        cfg.vision.angle_max_deg = v.value("angle_max_deg", 360.0);
        cfg.vision.angle_step_coarse_deg = v.value("angle_step_coarse_deg", 3.0);
        cfg.vision.angle_step_fine_deg = v.value("angle_step_fine_deg", 0.5);
        cfg.vision.match_score_threshold = v.value("match_score_threshold", 0.82);
    }

    if (j.contains("camera")) {
        const auto& cam = j["camera"];
        if (cam.contains("homography_cam_robot")) {
            auto h_json = cam["homography_cam_robot"];
            if (h_json.is_array() && h_json.size() == 3) {
                cv::Mat H = cv::Mat::eye(3, 3, CV_64F);
                for (int r = 0; r < 3; ++r) {
                    for (int c = 0; c < 3; ++c) {
                        H.at<double>(r, c) = h_json[r][c].get<double>();
                    }
                }
                cfg.camera.H_cam_robot = H;
            }
        }
    }

    if (j.contains("motion")) {
        const auto& m = j["motion"];
        cfg.motion.z_safe = m.value("z_safe", 20.0);
        cfg.motion.z_work = m.value("z_work", 2.0);
        cfg.motion.feed_rate = m.value("feed_rate", 1200.0);
        cfg.motion.rapid_feed = m.value("rapid_feed", 3000.0);
        cfg.motion.valve_open_delay_ms = m.value("valve_open_delay_ms", 100);
        cfg.motion.valve_close_delay_ms = m.value("valve_close_delay_ms", 50);
        cfg.motion.valve_close_advance_mm = m.value("valve_close_advance_mm", 1.0);

        if (m.contains("workspace")) {
            const auto& ws = m["workspace"];
            cfg.motion.x_min = ws.value("x_min", 0.0);
            cfg.motion.x_max = ws.value("x_max", 500.0);
            cfg.motion.y_min = ws.value("y_min", 0.0);
            cfg.motion.y_max = ws.value("y_max", 500.0);
            cfg.motion.z_min = ws.value("z_min", -10.0);
            cfg.motion.z_max = ws.value("z_max", 200.0);
        }
    }

    if (j.contains("dispense_paths")) {
        cfg.dispense_paths.clear();
        for (const auto& pj : j["dispense_paths"]) {
            DispensePath p;
            p.id = pj.value("id", "path_001");
            p.feed_rate_override = pj.value("feed_rate_override", 0.0);

            if (pj.contains("points")) {
                const auto& pts_arr = pj["points"];
                if (pts_arr.size() >= 2) {
                    for (size_t i = 1; i < pts_arr.size(); ++i) {
                        DispenseSegment seg;
                        seg.type = SegmentType::Line;
                        seg.start = Point3D(pts_arr[i - 1][0].get<double>(), pts_arr[i - 1][1].get<double>(), 0.0);
                        seg.end = Point3D(pts_arr[i][0].get<double>(), pts_arr[i][1].get<double>(), 0.0);
                        seg.samples = {seg.start, seg.end};
                        p.segments.push_back(seg);
                    }
                }
            }
            cfg.dispense_paths.push_back(p);
        }
    }

    return cfg;
}

bool JobConfig::save_to_file(const std::string& filepath, std::string& err) const {
    try {
        std::ofstream ofs(filepath);
        if (!ofs.is_open()) {
            err = "Failed to open file for writing: " + filepath;
            return false;
        }
        ofs << to_json().dump(4);
        return true;
    } catch (const std::exception& e) {
        err = e.what();
        return false;
    }
}

bool JobConfig::load_from_file(const std::string& filepath, JobConfig& out_cfg, std::string& err) {
    try {
        std::ifstream ifs(filepath);
        if (!ifs.is_open()) {
            err = "Failed to open file for reading: " + filepath;
            return false;
        }
        nlohmann::json j;
        ifs >> j;
        out_cfg = from_json(j);
        return true;
    } catch (const std::exception& e) {
        err = e.what();
        return false;
    }
}

bool JobPackage::export_package(const std::string& output_dir, std::string& err) const {
    try {
        fs::create_directories(output_dir);

        std::string cfg_path = (fs::path(output_dir) / "job_config.json").string();
        if (!config.save_to_file(cfg_path, err)) {
            return false;
        }

        if (!template_model_image.empty()) {
            std::string tpl_path = (fs::path(output_dir) / "template_model.png").string();
            if (!cv::imwrite(tpl_path, template_model_image)) {
                err = "Failed to write template_model.png";
                return false;
            }
        }

        if (!preview_image.empty()) {
            std::string prev_path = (fs::path(output_dir) / "preview.png").string();
            cv::imwrite(prev_path, preview_image);
        }

        std::string readme_path = (fs::path(output_dir) / "README.txt").string();
        std::ofstream ofs_readme(readme_path);
        if (ofs_readme.is_open()) {
            ofs_readme << "3D STEP Dispensing Viewer - Job Package\n";
            ofs_readme << "=======================================\n";
            ofs_readme << "Job Name: " << config.job_name << "\n";
            ofs_readme << "Units: " << config.units << "\n";
            ofs_readme << "Source CAD: " << config.cad_source_file << "\n";
            ofs_readme << "Dispense Paths Count: " << config.dispense_paths.size() << "\n";
            ofs_readme << "Z Safe: " << config.motion.z_safe << " mm\n";
            ofs_readme << "Z Work: " << config.motion.z_work << " mm\n";
            ofs_readme << "Feed Rate: " << config.motion.feed_rate << " mm/min\n";
            ofs_readme << "Valve Off Advance Delta L: " << config.motion.valve_close_advance_mm << " mm\n";
        }

        std::string path_json_path = (fs::path(output_dir) / "dispense_path.json").string();
        std::ofstream ofs_paths(path_json_path);
        if (ofs_paths.is_open()) {
            nlohmann::json pj = nlohmann::json::array();
            for (const auto& path : config.dispense_paths) {
                nlohmann::json item;
                item["id"] = path.id;
                nlohmann::json pts = nlohmann::json::array();
                for (const auto& pt : path.to_polyline_2d()) {
                    pts.push_back({pt.x, pt.y});
                }
                item["points"] = pts;
                pj.push_back(item);
            }
            ofs_paths << pj.dump(4);
        }

        return true;
    } catch (const std::exception& e) {
        err = e.what();
        return false;
    }
}

bool JobPackage::import_package(const std::string& input_dir, JobPackage& out_pkg, std::string& err) {
    try {
        fs::path dir(input_dir);
        if (!fs::exists(dir) || !fs::is_directory(dir)) {
            err = "Directory does not exist: " + input_dir;
            return false;
        }

        fs::path cfg_path = dir / "job_config.json";
        if (!JobConfig::load_from_file(cfg_path.string(), out_pkg.config, err)) {
            return false;
        }

        fs::path tpl_path = dir / "template_model.png";
        if (fs::exists(tpl_path)) {
            out_pkg.template_model_image = cv::imread(tpl_path.string(), cv::IMREAD_GRAYSCALE);
        }

        fs::path prev_path = dir / "preview.png";
        if (fs::exists(prev_path)) {
            out_pkg.preview_image = cv::imread(prev_path.string(), cv::IMREAD_COLOR);
        }

        return true;
    } catch (const std::exception& e) {
        err = e.what();
        return false;
    }
}

} // namespace glue
