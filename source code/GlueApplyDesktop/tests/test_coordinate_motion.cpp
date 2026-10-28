#include <gtest/gtest.h>
#include "motion_dispatcher/coordinate_mapper.hpp"
#include "motion_dispatcher/gcode_generator.hpp"
#include "shared_types/coordinate_transform.hpp"
#include "shared_types/geometry_types.hpp"
#include "shared_types/vision_types.hpp"
#include "shared_types/dispense_path.hpp"
#include "shared_types/motion_types.hpp"
#include "shared_types/error_types.hpp"
#include <cmath>

namespace glue {
namespace {

VisionTemplate create_test_template() {
    VisionTemplate tpl;
    tpl.width = 400;
    tpl.height = 300;
    tpl.pixels_per_mm = 5.0; // 5 px per mm
    tpl.padding_px = 20;
    tpl.cad_min_x = -36.0;
    tpl.cad_max_x = 36.0;
    tpl.cad_min_y = -26.0;
    tpl.cad_max_y = 26.0;
    tpl.center_u = 200.0;
    tpl.center_v = 150.0;
    return tpl;
}

MatchResult create_valid_match() {
    MatchResult match;
    match.valid = true;
    match.score = 0.95;
    match.u_px = 500.0;
    match.v_px = 400.0;
    match.theta_deg = 0.0;
    return match;
}

cv::Mat create_test_homography() {
    // Maps camera px (u, v) -> robot mm (X_r, Y_r)
    // Scale: 0.2 mm/px, Translation: (+50.0 mm, +60.0 mm)
    cv::Mat H = cv::Mat::eye(3, 3, CV_64F);
    H.at<double>(0, 0) = 0.2;
    H.at<double>(1, 1) = 0.2;
    H.at<double>(0, 2) = 50.0;
    H.at<double>(1, 2) = 60.0;
    return H;
}

DispensePath create_straight_test_path(double length_mm = 20.0) {
    DispensePath path;
    path.id = "test_path_1";
    DispenseSegment seg;
    seg.type = SegmentType::Line;
    seg.start = Point3D(0.0, 0.0, 0.0);
    seg.end = Point3D(length_mm, 0.0, 0.0);
    path.segments.push_back(seg);
    return path;
}

} // namespace

class CoordinateMotionTest : public ::testing::Test {
protected:
    VisionTemplate tpl;
    MatchResult match;
    cv::Mat H_cam_robot;

    void SetUp() override {
        tpl = create_test_template();
        match = create_valid_match();
        H_cam_robot = create_test_homography();
    }
};

TEST_F(CoordinateMotionTest, CadToRobotMapping) {
    Point2D p_cad(0.0, 0.0); // Center of working face
    Point2D p_robot = CoordinateMapper::cad_to_robot(p_cad, tpl, match, H_cam_robot);

    // p_cad(0,0) in template pixel coords:
    // u = (0 - (-36))*5 + 20 = 200
    // v = (26 - 0)*5 + 20 = 150
    // matches (tpl.center_u, tpl.center_v).
    // In camera image with match (u=500, v=400, theta=0):
    // u_cam = 500, v_cam = 400.
    // In robot frame via H (scale=0.2, offset=(50, 60)):
    // X_r = 500 * 0.2 + 50 = 150 mm
    // Y_r = 400 * 0.2 + 60 = 140 mm
    EXPECT_NEAR(p_robot.x, 150.0, 1e-2);
    EXPECT_NEAR(p_robot.y, 140.0, 1e-2);
}

TEST_F(CoordinateMotionTest, CadToRobotInvalidMatchThrows) {
    MatchResult invalid_match = match;
    invalid_match.valid = false;
    EXPECT_THROW(CoordinateMapper::cad_to_robot(Point2D(0, 0), tpl, invalid_match, H_cam_robot),
                 MatchRejectedError);
}

TEST_F(CoordinateMotionTest, CalibrateCamRobotHomography) {
    std::vector<Point2D> cam_pts = {
        {100.0, 100.0},
        {500.0, 100.0},
        {500.0, 400.0},
        {100.0, 400.0}
    };
    std::vector<Point2D> robot_pts = {
        {50.0, 50.0},
        {250.0, 50.0},
        {250.0, 200.0},
        {50.0, 200.0}
    };

    cv::Mat H = CoordinateMapper::calibrate_cam_robot(cam_pts, robot_pts);
    ASSERT_FALSE(H.empty());
    EXPECT_EQ(H.rows, 3);
    EXPECT_EQ(H.cols, 3);

    for (size_t i = 0; i < cam_pts.size(); ++i) {
        cv::Mat pt_cam = (cv::Mat_<double>(3, 1) << cam_pts[i].x, cam_pts[i].y, 1.0);
        cv::Mat pt_rob = H * pt_cam;
        double x_r = pt_rob.at<double>(0) / pt_rob.at<double>(2);
        double y_r = pt_rob.at<double>(1) / pt_rob.at<double>(2);

        EXPECT_NEAR(x_r, robot_pts[i].x, 1e-2);
        EXPECT_NEAR(y_r, robot_pts[i].y, 1e-2);
    }
}

TEST_F(CoordinateMotionTest, TransformPathToRobot) {
    DispensePath path_cad = create_straight_test_path(20.0);
    DispensePath path_rob = CoordinateMapper::transform_path_to_robot(path_cad, tpl, match, H_cam_robot);

    EXPECT_EQ(path_rob.id, path_cad.id);
    ASSERT_EQ(path_rob.segments.size(), 1u);
    EXPECT_NEAR(path_rob.total_length_mm(), 20.0, 1e-2); // Orthogonal isometric scale 1.0 mm/mm
}

TEST_F(CoordinateMotionTest, GcodeGeneratorSafetyWorkspaceViolation) {
    MotionConfig mcfg;
    mcfg.x_min = 0.0;
    mcfg.x_max = 200.0;
    mcfg.y_min = 0.0;
    mcfg.y_max = 200.0;
    mcfg.z_min = 0.0;
    mcfg.z_max = 100.0;

    GcodeGenerator gen(mcfg);

    // Path out of bounds (X = 350 > 200)
    DispensePath out_path;
    DispenseSegment seg;
    seg.start = Point3D(50.0, 50.0, 0.0);
    seg.end = Point3D(350.0, 50.0, 0.0);
    out_path.segments.push_back(seg);

    GcodeStats stats;
    EXPECT_THROW(gen.generate_gcode({out_path}, stats), WorkspaceViolationError);
}

TEST_F(CoordinateMotionTest, GcodeGeneratorInvalidConfigThrows) {
    MotionConfig bad_cfg;
    bad_cfg.feed_rate = -50.0; // Invalid
    GcodeGenerator gen(bad_cfg);

    DispensePath path;
    DispenseSegment seg;
    seg.start = Point3D(50, 50, 0);
    seg.end = Point3D(60, 50, 0);
    path.segments.push_back(seg);

    GcodeStats stats;
    EXPECT_THROW(gen.generate_gcode({path}, stats), InvalidMotionConfigError);
}

TEST_F(CoordinateMotionTest, GcodeGeneratorEarlyValveShutoff) {
    MotionConfig mcfg;
    mcfg.x_min = 0.0;
    mcfg.x_max = 300.0;
    mcfg.y_min = 0.0;
    mcfg.y_max = 300.0;
    mcfg.z_safe = 15.0;
    mcfg.z_work = 1.0;
    mcfg.feed_rate = 600.0;
    mcfg.rapid_feed = 2400.0;
    mcfg.valve_close_advance_mm = 2.0;

    GcodeGenerator gen(mcfg);

    DispensePath path;
    DispenseSegment seg;
    seg.start = Point3D(50.0, 50.0, 0.0);
    seg.end = Point3D(70.0, 50.0, 0.0); // 20 mm path
    path.segments.push_back(seg);

    GcodeStats stats;
    std::string gcode = gen.generate_gcode({path}, stats);

    EXPECT_GT(stats.line_count, 10u);
    EXPECT_NEAR(stats.total_dispense_distance_mm, 20.0, 1e-2);
    EXPECT_EQ(stats.valve_cycles, 1u);

    // Verify critical RS-274 commands are present
    EXPECT_NE(gcode.find("G21"), std::string::npos); // Millimeters
    EXPECT_NE(gcode.find("G90"), std::string::npos); // Absolute
    EXPECT_NE(gcode.find("M8"), std::string::npos);  // Valve ON
    EXPECT_NE(gcode.find("M9"), std::string::npos);  // Valve OFF
    EXPECT_NE(gcode.find("Early shutoff Delta L"), std::string::npos);
    EXPECT_NE(gcode.find("G0 Z15.000"), std::string::npos); // Safe retract
    EXPECT_NE(gcode.find("M2"), std::string::npos);  // Program end
}

} // namespace glue
