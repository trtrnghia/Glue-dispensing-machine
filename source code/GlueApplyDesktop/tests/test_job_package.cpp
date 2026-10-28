#include <gtest/gtest.h>
#include "shared_types/job_config.hpp"
#include "shared_types/error_types.hpp"
#include <filesystem>
#include <fstream>
#include <opencv2/imgproc.hpp>

namespace fs = std::filesystem;

namespace glue {
namespace {

JobConfig create_sample_job_config() {
    JobConfig cfg;
    cfg.schema_version = "1.0";
    cfg.job_name = "test_seal_dispensing";
    cfg.units = "mm";
    cfg.cad_source_file = "resources/TOP_LID.step";

    cfg.working_face.face_id = 42;
    cfg.working_face.is_planar = true;
    cfg.working_face.area = 1520.5;
    cfg.working_face.center = Point3D(10.0, 20.0, 30.0);
    cfg.working_face.normal = Vector3D(0.0, 0.0, 1.0);
    cfg.working_face.axis_x = Vector3D(1.0, 0.0, 0.0);
    cfg.working_face.axis_y = Vector3D(0.0, 1.0, 0.0);

    cfg.vision.pixels_per_mm = 6.0;
    cfg.vision.padding_px = 35;
    cfg.vision.pyramid_levels = 3;
    cfg.vision.angle_min_deg = 0.0;
    cfg.vision.angle_max_deg = 180.0;
    cfg.vision.angle_step_coarse_deg = 2.0;
    cfg.vision.angle_step_fine_deg = 0.5;
    cfg.vision.match_score_threshold = 0.85;

    cfg.motion.z_safe = 25.0;
    cfg.motion.z_work = 1.5;
    cfg.motion.feed_rate = 800.0;
    cfg.motion.rapid_feed = 2500.0;
    cfg.motion.valve_close_advance_mm = 1.8;
    cfg.motion.x_min = 0.0;
    cfg.motion.x_max = 400.0;
    cfg.motion.y_min = 0.0;
    cfg.motion.y_max = 400.0;
    cfg.motion.z_min = -5.0;
    cfg.motion.z_max = 150.0;

    DispensePath path;
    path.id = "seal_groove_path";
    DispenseSegment seg1;
    seg1.type = SegmentType::Line;
    seg1.start = Point3D(-30.0, -15.0, 0.0);
    seg1.end = Point3D(30.0, -15.0, 0.0);
    seg1.samples = {seg1.start, seg1.end};

    DispenseSegment seg2;
    seg2.type = SegmentType::Line;
    seg2.start = Point3D(30.0, -15.0, 0.0);
    seg2.end = Point3D(30.0, 15.0, 0.0);
    seg2.samples = {seg2.start, seg2.end};

    path.segments.push_back(seg1);
    path.segments.push_back(seg2);
    cfg.dispense_paths.push_back(path);

    return cfg;
}

} // namespace

class JobPackageTest : public ::testing::Test {
protected:
    fs::path temp_dir;

    void SetUp() override {
        temp_dir = fs::temp_directory_path() / "glue_job_package_test";
        fs::create_directories(temp_dir);
    }

    void TearDown() override {
        std::error_code ec;
        fs::remove_all(temp_dir, ec);
    }
};

TEST_F(JobPackageTest, ConfigJsonRoundtrip) {
    JobConfig original = create_sample_job_config();

    nlohmann::json j = original.to_json();
    JobConfig loaded = JobConfig::from_json(j);

    EXPECT_EQ(loaded.schema_version, original.schema_version);
    EXPECT_EQ(loaded.job_name, original.job_name);
    EXPECT_EQ(loaded.units, original.units);
    EXPECT_EQ(loaded.cad_source_file, original.cad_source_file);

    EXPECT_EQ(loaded.working_face.face_id, original.working_face.face_id);
    EXPECT_NEAR(loaded.working_face.area, original.working_face.area, 1e-4);
    EXPECT_NEAR(loaded.working_face.center.x, original.working_face.center.x, 1e-4);
    EXPECT_NEAR(loaded.working_face.normal.z, original.working_face.normal.z, 1e-4);

    EXPECT_NEAR(loaded.vision.pixels_per_mm, original.vision.pixels_per_mm, 1e-4);
    EXPECT_EQ(loaded.vision.padding_px, original.vision.padding_px);
    EXPECT_NEAR(loaded.vision.match_score_threshold, original.vision.match_score_threshold, 1e-4);

    EXPECT_NEAR(loaded.motion.z_safe, original.motion.z_safe, 1e-4);
    EXPECT_NEAR(loaded.motion.z_work, original.motion.z_work, 1e-4);
    EXPECT_NEAR(loaded.motion.feed_rate, original.motion.feed_rate, 1e-4);
    EXPECT_NEAR(loaded.motion.valve_close_advance_mm, original.motion.valve_close_advance_mm, 1e-4);

    ASSERT_EQ(loaded.dispense_paths.size(), original.dispense_paths.size());
    EXPECT_EQ(loaded.dispense_paths[0].id, original.dispense_paths[0].id);
    ASSERT_EQ(loaded.dispense_paths[0].segments.size(), original.dispense_paths[0].segments.size());
    EXPECT_NEAR(loaded.dispense_paths[0].segments[0].start.x, 
                original.dispense_paths[0].segments[0].start.x, 1e-4);
}

TEST_F(JobPackageTest, ValidationChecks) {
    JobConfig cfg = create_sample_job_config();
    std::string err;
    EXPECT_TRUE(cfg.validate(err));

    // Empty paths
    JobConfig no_paths = cfg;
    no_paths.dispense_paths.clear();
    EXPECT_FALSE(no_paths.validate(err));
    EXPECT_NE(err.find("No dispense paths"), std::string::npos);

    // Negative feedrate
    JobConfig bad_motion = cfg;
    bad_motion.motion.feed_rate = -100.0;
    EXPECT_FALSE(bad_motion.validate(err));

    // z_work >= z_safe
    JobConfig bad_z = cfg;
    bad_z.motion.z_work = 30.0;
    bad_z.motion.z_safe = 20.0;
    EXPECT_FALSE(bad_z.validate(err));
}

TEST_F(JobPackageTest, ExportAndImportPackage) {
    JobPackage pkg;
    pkg.config = create_sample_job_config();

    // Create synthetic template image
    pkg.template_model_image = cv::Mat::zeros(200, 300, CV_8UC1);
    cv::rectangle(pkg.template_model_image, cv::Rect(50, 40, 200, 120), cv::Scalar(255), 2);

    // Create synthetic preview image
    pkg.preview_image = cv::Mat::zeros(200, 300, CV_8UC3);
    cv::circle(pkg.preview_image, cv::Point(150, 100), 40, cv::Scalar(0, 255, 0), -1);

    std::string export_dir = (temp_dir / "exported_job").string();
    std::string err;
    ASSERT_TRUE(pkg.export_package(export_dir, err)) << "Export failed: " << err;

    // Verify files on disk
    EXPECT_TRUE(fs::exists(fs::path(export_dir) / "job_config.json"));
    EXPECT_TRUE(fs::exists(fs::path(export_dir) / "template_model.png"));
    EXPECT_TRUE(fs::exists(fs::path(export_dir) / "README.txt"));
    EXPECT_TRUE(fs::exists(fs::path(export_dir) / "dispense_path.json"));

    // Import package
    JobPackage imported_pkg;
    ASSERT_TRUE(JobPackage::import_package(export_dir, imported_pkg, err)) << "Import failed: " << err;

    EXPECT_EQ(imported_pkg.config.job_name, pkg.config.job_name);
    EXPECT_EQ(imported_pkg.config.dispense_paths.size(), pkg.config.dispense_paths.size());
    EXPECT_FALSE(imported_pkg.template_model_image.empty());
    EXPECT_EQ(imported_pkg.template_model_image.cols, pkg.template_model_image.cols);
    EXPECT_EQ(imported_pkg.template_model_image.rows, pkg.template_model_image.rows);
}

TEST_F(JobPackageTest, CorruptedPackageImportReturnsError) {
    JobPackage pkg;
    std::string err;

    // 1. Non-existent directory
    EXPECT_FALSE(JobPackage::import_package((temp_dir / "non_existent_dir").string(), pkg, err));
    EXPECT_FALSE(err.empty());

    // 2. Directory missing job_config.json
    fs::path empty_dir = temp_dir / "empty_dir";
    fs::create_directories(empty_dir);
    EXPECT_FALSE(JobPackage::import_package(empty_dir.string(), pkg, err));
    EXPECT_FALSE(err.empty());

    // 3. Directory with corrupted JSON
    fs::path bad_json_dir = temp_dir / "bad_json_dir";
    fs::create_directories(bad_json_dir);
    {
        std::ofstream ofs(bad_json_dir / "job_config.json");
        ofs << "{ this is not valid json : [ }";
    }
    EXPECT_FALSE(JobPackage::import_package(bad_json_dir.string(), pkg, err));
    EXPECT_FALSE(err.empty());
}

} // namespace glue
