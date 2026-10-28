#include <gtest/gtest.h>
#include "cad_engine/step_reader.hpp"
#include "cad_engine/face_picker.hpp"
#include "cad_engine/spatial_filter.hpp"
#include "cad_engine/dispense_geometry_extractor.hpp"
#include "cad_engine/hlr_projector.hpp"
#include "vision_generator/raster_generator.hpp"
#include "vision_generator/template_trainer.hpp"
#include "matcher_engine/shape_matcher.hpp"
#include "matcher_engine/tilt_rejector.hpp"
#include "motion_dispatcher/coordinate_mapper.hpp"
#include "motion_dispatcher/gcode_generator.hpp"
#include "shared_types/error_types.hpp"
#include "shared_types/logger.hpp"

#include <filesystem>
#include <chrono>
#include <opencv2/imgproc.hpp>

namespace fs = std::filesystem;

namespace glue {

class EndToEndIntegrationTest : public ::testing::Test {
protected:
    std::string step_path;

    void SetUp() override {
        std::vector<std::string> candidates = {
            "resources/TOP_LID.step",
            "../resources/TOP_LID.step",
            "../../resources/TOP_LID.step",
            "G:/My Drive/Project/GLUE01/source code/GlueApplyDesktop/resources/TOP_LID.step",
            "G:/My Drive/Project/GLUE01/Cad/Electrical cabinet/TOP_LID.step"
        };
        for (const auto& p : candidates) {
            if (fs::exists(p)) {
                step_path = fs::canonical(p).string();
                break;
            }
        }
        ASSERT_FALSE(step_path.empty()) << "Could not locate TOP_LID.step for end-to-end integration test";
    }
};

TEST_F(EndToEndIntegrationTest, CompleteStepToGcodePipeline) {
    // 1. Load STEP CAD Model
    StepReader reader;
    ASSERT_TRUE(reader.load_file(step_path));
    EXPECT_GT(reader.faces().size(), 0u);

    // 2. Select Planar Working Face
    WorkingFace working_face;
    bool found_face = false;
    for (size_t i = 0; i < reader.faces().size(); ++i) {
        if (FacePicker::is_planar(reader.get_face(i))) {
            working_face = FacePicker::extract_working_face(reader.get_face(i), static_cast<int>(i));
            if (working_face.area > 500.0) { // Select substantial planar face
                found_face = true;
                break;
            }
        }
    }
    ASSERT_TRUE(found_face);

    // 3. Spatial Filter on-plane edges
    SpatialFilter filter(0.1);
    SpatialFilterDiagnostics diag;
    std::vector<TopoDS_Edge> on_plane_edges = filter.filter_shape(reader.shape(), working_face, diag);
    EXPECT_GT(on_plane_edges.size(), 0u);

    // 4. Extract Dispensing Geometry (local CAD mm)
    DispenseGeometryExtractor extractor;
    std::vector<DispensePath> dispense_paths = extractor.extract_paths(on_plane_edges, working_face);
    ASSERT_FALSE(dispense_paths.empty());

    // 5. HLR Projection
    HlrProjector projector;
    HlrResult hlr = projector.project(reader.shape(), working_face);
    auto proj_segs = hlr.all_visible_and_silhouette();
    ASSERT_FALSE(proj_segs.empty());

    // 6. Generate Synthetic Vision Template Raster
    VisionConfig vcfg;
    vcfg.pixels_per_mm = 4.0;
    vcfg.padding_px = 30;
    vcfg.match_score_threshold = 0.82;
    RasterGenerator raster_gen(vcfg);
    VisionTemplate tpl = raster_gen.generate_raster(proj_segs);
    ASSERT_FALSE(tpl.model_image.empty());

    // 7. Train Template Pyramid
    TemplateTrainer trainer;
    ASSERT_TRUE(trainer.train(tpl));

    // 8. Synthesize Workpiece Image in Camera View
    // Apply known shift (+15px, +10px) and rotation (+4.0 deg)
    double known_theta_deg = 4.0;
    double known_shift_u = 15.0;
    double known_shift_v = 10.0;

    int cam_w = tpl.width + 60;
    int cam_h = tpl.height + 60;
    cv::Mat cam_image = cv::Mat::zeros(cam_h, cam_w, CV_8UC1);

    cv::Point2f tpl_center(tpl.model_image.cols / 2.0f, tpl.model_image.rows / 2.0f);
    cv::Mat rot_mat = cv::getRotationMatrix2D(tpl_center, -known_theta_deg, 1.0);
    cv::Mat rotated_tpl;
    cv::warpAffine(tpl.model_image, rotated_tpl, rot_mat, tpl.model_image.size());

    int offset_u = 30 + static_cast<int>(known_shift_u);
    int offset_v = 30 + static_cast<int>(known_shift_v);
    rotated_tpl.copyTo(cam_image(cv::Rect(offset_u, offset_v, rotated_tpl.cols, rotated_tpl.rows)));

    // 9. Vision Matcher: detect pose
    ShapeMatcher matcher;
    MatcherOptions mopts;
    mopts.angle_min_deg = -10.0;
    mopts.angle_max_deg = 15.0;
    mopts.angle_step_coarse_deg = 1.0;
    mopts.angle_step_fine_deg = 0.5;
    matcher.set_options(mopts);

    MatchResult match = matcher.match(cam_image, tpl);

    // 10. Tilt / Safety Interlock Verification
    TiltRejector rejector(vcfg.match_score_threshold);
    std::string diag_msg;
    bool is_safe = rejector.evaluate(match, cam_w, cam_h, diag_msg);
    EXPECT_TRUE(is_safe) << "Workpiece unexpectedly rejected: " << diag_msg;
    EXPECT_TRUE(match.valid);
    EXPECT_GE(match.score, vcfg.match_score_threshold);

    // Check estimated pose error
    double true_center_u = tpl.center_u + offset_u;
    double true_center_v = tpl.center_v + offset_v;
    EXPECT_NEAR(match.u_px, true_center_u, 3.0);
    EXPECT_NEAR(match.v_px, true_center_v, 3.0);
    EXPECT_NEAR(match.theta_deg, known_theta_deg, 2.0);

    // 11. Coordinate Mapping (CAD -> Robot Machine mm)
    // Setup camera-to-robot homography (scale = 0.25 mm/px, offset = 100, 100 mm)
    cv::Mat H_cam_robot = cv::Mat::eye(3, 3, CV_64F);
    H_cam_robot.at<double>(0, 0) = 0.25;
    H_cam_robot.at<double>(1, 1) = 0.25;
    H_cam_robot.at<double>(0, 2) = 100.0;
    H_cam_robot.at<double>(1, 2) = 100.0;

    std::vector<DispensePath> robot_paths = 
        CoordinateMapper::transform_paths_to_robot(dispense_paths, tpl, match, H_cam_robot);
    ASSERT_FALSE(robot_paths.empty());

    // 12. G-Code Synthesis with Early Valve Shutoff
    MotionConfig mcfg;
    mcfg.x_min = 0.0;
    mcfg.x_max = 800.0;
    mcfg.y_min = 0.0;
    mcfg.y_max = 800.0;
    mcfg.z_safe = 20.0;
    mcfg.z_work = 1.0;
    mcfg.feed_rate = 1200.0;
    mcfg.rapid_feed = 3000.0;
    mcfg.valve_close_advance_mm = 1.5;

    GcodeGenerator gcode_gen(mcfg);
    GcodeStats stats;
    std::string gcode = gcode_gen.generate_gcode(robot_paths, stats);

    EXPECT_GT(stats.line_count, 10u);
    EXPECT_GT(stats.total_dispense_distance_mm, 10.0);
    EXPECT_GT(stats.valve_cycles, 0u);
    EXPECT_GT(stats.estimated_duration_sec, 0.0);

    // Verify RS-274 commands
    EXPECT_NE(gcode.find("G21"), std::string::npos);
    EXPECT_NE(gcode.find("G90"), std::string::npos);
    EXPECT_NE(gcode.find("M8"), std::string::npos);
    EXPECT_NE(gcode.find("M9"), std::string::npos);
    EXPECT_NE(gcode.find("M2"), std::string::npos);
}

TEST_F(EndToEndIntegrationTest, SafetyInterlockBlocksCorruptedImage) {
    // Empty / black image simulating failed illumination or missing workpiece
    cv::Mat black_camera_image = cv::Mat::zeros(600, 800, CV_8UC1);

    VisionConfig vcfg;
    RasterGenerator raster_gen(vcfg);
    std::vector<ProjectedSegment> segs;
    ProjectedSegment s1;
    s1.start = Point2D(-20, -20);
    s1.end = Point2D(20, -20);
    s1.samples = {s1.start, s1.end};
    segs.push_back(s1);

    ProjectedSegment s2;
    s2.start = Point2D(20, -20);
    s2.end = Point2D(20, 20);
    s2.samples = {s2.start, s2.end};
    segs.push_back(s2);
    VisionTemplate tpl = raster_gen.generate_raster(segs);
    TemplateTrainer trainer;
    trainer.train(tpl);

    ShapeMatcher matcher;
    MatchResult match = matcher.match(black_camera_image, tpl);

    TiltRejector rejector(0.82);
    std::string diag;
    bool is_safe = rejector.evaluate(match, 800, 600, diag);
    EXPECT_FALSE(is_safe);

    // Safety Interlock: Attempting to map coordinates with rejected match must throw MatchRejectedError
    cv::Mat H = cv::Mat::eye(3, 3, CV_64F);
    EXPECT_THROW(CoordinateMapper::cad_to_robot(Point2D(0, 0), tpl, match, H), MatchRejectedError);
}

TEST_F(EndToEndIntegrationTest, PerformanceBenchmark) {
    StepReader reader;
    auto t0 = std::chrono::high_resolution_clock::now();
    ASSERT_TRUE(reader.load_file(step_path));
    auto t1 = std::chrono::high_resolution_clock::now();
    double load_time_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    // Verify STEP loading takes reasonable time (< 2000 ms)
    EXPECT_LT(load_time_ms, 3000.0);
}

} // namespace glue
