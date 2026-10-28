#include <gtest/gtest.h>
#include "vision_generator/raster_generator.hpp"
#include "vision_generator/template_trainer.hpp"
#include "matcher_engine/shape_matcher.hpp"
#include "matcher_engine/tilt_rejector.hpp"
#include "shared_types/geometry_types.hpp"
#include "shared_types/vision_types.hpp"
#include <opencv2/imgproc.hpp>
#include <cmath>

namespace glue {
namespace {

// Helper: create a synthetic rectangle wireframe in local CAD mm (80mm x 40mm)
std::vector<ProjectedSegment> create_test_rectangle_segments(double width = 80.0, double height = 40.0) {
    std::vector<ProjectedSegment> segs;
    double hw = width / 2.0;
    double hh = height / 2.0;

    auto add_line = [&](Point2D p1, Point2D p2) {
        ProjectedSegment seg;
        seg.start = p1;
        seg.end = p2;
        seg.samples = {p1, p2};
        seg.type = SegmentType::Line;
        seg.visibility = EdgeVisibility::Visible;
        segs.push_back(seg);
    };

    // Bottom, Right, Top, Left edges
    add_line(Point2D(-hw, -hh), Point2D(hw, -hh));
    add_line(Point2D(hw, -hh), Point2D(hw, hh));
    add_line(Point2D(hw, hh), Point2D(-hw, hh));
    add_line(Point2D(-hw, hh), Point2D(-hw, -hh));

    return segs;
}

// Helper: create concentric circular polylines in CAD mm
std::vector<Polyline2D> create_test_concentric_circles(const std::vector<double>& radii, int num_pts = 64) {
    std::vector<Polyline2D> circles;
    for (double r : radii) {
        Polyline2D poly;
        for (int i = 0; i <= num_pts; ++i) {
            double angle = 2.0 * M_PI * i / num_pts;
            poly.push_back(Point2D(r * std::cos(angle), r * std::sin(angle)));
        }
        circles.push_back(poly);
    }
    return circles;
}

} // namespace

class VisionMatcherTest : public ::testing::Test {
protected:
    VisionConfig config;
    std::vector<ProjectedSegment> segments;

    void SetUp() override {
        config.pixels_per_mm = 5.0; // 5 px/mm
        config.padding_px = 30;
        config.line_thickness_px = 2;
        config.gaussian_sigma = 0.5;
        segments = create_test_rectangle_segments(80.0, 40.0);
    }
};

TEST_F(VisionMatcherTest, RasterGeneratorDimensionsAndScale) {
    RasterGenerator raster_gen(config);
    VisionTemplate tpl = raster_gen.generate_raster(segments);

    EXPECT_FALSE(tpl.model_image.empty());
    EXPECT_EQ(tpl.model_image.channels(), 1);
    EXPECT_GT(tpl.width, 0);
    EXPECT_GT(tpl.height, 0);

    // 80mm @ 5 px/mm = 400px + 60px padding = ~460px
    // 40mm @ 5 px/mm = 200px + 60px padding = ~260px
    EXPECT_NEAR(tpl.pixels_per_mm, 5.0, 0.01);
    EXPECT_NEAR(static_cast<double>(tpl.width), 460.0, 5.0);
    EXPECT_NEAR(static_cast<double>(tpl.height), 260.0, 5.0);

    EXPECT_NEAR(tpl.center_u, tpl.width / 2.0, 1.0);
    EXPECT_NEAR(tpl.center_v, tpl.height / 2.0, 1.0);
}

TEST_F(VisionMatcherTest, TemplateTrainerPyramidExtraction) {
    RasterGenerator raster_gen(config);
    VisionTemplate tpl = raster_gen.generate_raster(segments);

    TemplateTrainer trainer;
    bool ok = trainer.train(tpl);
    EXPECT_TRUE(ok);

    EXPECT_GE(tpl.levels.size(), 2u);
    for (size_t lvl = 0; lvl < tpl.levels.size(); ++lvl) {
        const auto& level = tpl.levels[lvl];
        EXPECT_EQ(level.level, static_cast<int>(lvl));
        EXPECT_GT(level.features.size(), 0u);
        EXPECT_GT(level.scale, 0.0);

        for (const auto& f : level.features) {
            EXPECT_GT(f.weight, 0.0);
            double dir_len = std::sqrt(f.nx * f.nx + f.ny * f.ny);
            EXPECT_NEAR(dir_len, 1.0, 1e-2);
        }
    }
}

TEST_F(VisionMatcherTest, ShapeMatcherIdentityPose) {
    RasterGenerator raster_gen(config);
    VisionTemplate tpl = raster_gen.generate_raster(segments);

    TemplateTrainer trainer;
    ASSERT_TRUE(trainer.train(tpl));

    ShapeMatcher matcher;
    MatcherOptions opts;
    opts.angle_min_deg = -5.0;
    opts.angle_max_deg = 5.0;
    opts.angle_step_coarse_deg = 1.0;
    opts.angle_step_fine_deg = 0.5;
    matcher.set_options(opts);

    // Target image is the template image placed inside a larger canvas
    int pad = 20;
    cv::Mat target = cv::Mat::zeros(tpl.height + 2 * pad, tpl.width + 2 * pad, CV_8UC1);
    tpl.model_image.copyTo(target(cv::Rect(pad, pad, tpl.width, tpl.height)));

    MatchResult res = matcher.match(target, tpl);

    EXPECT_TRUE(res.valid);
    EXPECT_GT(res.score, 0.85);
    EXPECT_NEAR(res.u_px, tpl.center_u + pad, 3.0);
    EXPECT_NEAR(res.v_px, tpl.center_v + pad, 3.0);
    EXPECT_NEAR(res.theta_deg, 0.0, 1.5);
}

TEST_F(VisionMatcherTest, ShapeMatcherRotatedPose) {
    RasterGenerator raster_gen(config);
    VisionTemplate tpl = raster_gen.generate_raster(segments);

    TemplateTrainer trainer;
    ASSERT_TRUE(trainer.train(tpl));

    double test_angle_deg = 10.0;
    cv::Point2f center(tpl.model_image.cols / 2.0f, tpl.model_image.rows / 2.0f);
    cv::Mat rot_mat = cv::getRotationMatrix2D(center, -test_angle_deg, 1.0);

    cv::Mat rotated;
    cv::warpAffine(tpl.model_image, rotated, rot_mat, tpl.model_image.size());

    int offset = 30;
    cv::Mat target = cv::Mat::zeros(tpl.height + 2 * offset, tpl.width + 2 * offset, CV_8UC1);
    rotated.copyTo(target(cv::Rect(offset, offset, rotated.cols, rotated.rows)));

    ShapeMatcher matcher;
    MatcherOptions opts;
    opts.angle_min_deg = 0.0;
    opts.angle_max_deg = 20.0;
    opts.angle_step_coarse_deg = 2.0;
    opts.angle_step_fine_deg = 0.5;
    matcher.set_options(opts);

    MatchResult res = matcher.match(target, tpl);

    EXPECT_TRUE(res.valid);
    EXPECT_GT(res.score, 0.80);
    EXPECT_NEAR(res.u_px, tpl.center_u + offset, 4.0);
    EXPECT_NEAR(res.v_px, tpl.center_v + offset, 4.0);
    EXPECT_NEAR(res.theta_deg, test_angle_deg, 2.0);
}

TEST_F(VisionMatcherTest, TiltRejectorValidAndInvalidCases) {
    TiltRejector rejector(0.82);
    int w = 1200;
    int h = 900;
    std::string diag;

    // 1. High score within bounds -> valid
    MatchResult valid_res;
    valid_res.valid = true;
    valid_res.score = 0.92;
    valid_res.u_px = 600.0;
    valid_res.v_px = 450.0;
    EXPECT_TRUE(rejector.evaluate(valid_res, w, h, diag));
    EXPECT_EQ(rejector.classify(valid_res, w, h), MatchSafetyStatus::Valid);

    // 2. Low score (tilt/distortion) -> reject
    MatchResult low_score_res = valid_res;
    low_score_res.score = 0.78;
    EXPECT_FALSE(rejector.evaluate(low_score_res, w, h, diag));
    EXPECT_EQ(rejector.classify(low_score_res, w, h), MatchSafetyStatus::InvalidScoreBelowThreshold);
    EXPECT_NE(diag.find("rejected"), std::string::npos);

    // 3. Out of bounds -> reject
    MatchResult oob_res = valid_res;
    oob_res.u_px = -50.0;
    EXPECT_FALSE(rejector.evaluate(oob_res, w, h, diag));
    EXPECT_EQ(rejector.classify(oob_res, w, h), MatchSafetyStatus::InvalidPoseOutOfBounds);

    // 4. Invalid flag -> reject
    MatchResult no_feat_res = valid_res;
    no_feat_res.valid = false;
    EXPECT_FALSE(rejector.evaluate(no_feat_res, w, h, diag));
    EXPECT_EQ(rejector.classify(no_feat_res, w, h), MatchSafetyStatus::InvalidNoFeatures);
}

TEST_F(VisionMatcherTest, ConcentricCirclesDiscriminationAndMatching) {
    // 1. Create a workpiece with 3 concentric circles: R=40mm (outer rim), R=25mm (step), R=12mm (bottom base)
    auto concentric = create_test_concentric_circles({40.0, 25.0, 12.0});

    RasterGenerator raster_gen(config);
    VisionTemplate tpl = raster_gen.generate_object_template(concentric);

    TemplateTrainer trainer;
    ASSERT_TRUE(trainer.train(tpl));

    ShapeMatcher matcher;
    MatcherOptions opts;
    opts.angle_min_deg = -5.0;
    opts.angle_max_deg = 5.0;
    opts.angle_step_coarse_deg = 1.0;
    opts.angle_step_fine_deg = 0.5;
    matcher.set_options(opts);

    // Synthetic camera image with all 3 concentric rings
    int pad = 25;
    cv::Mat target = cv::Mat::zeros(tpl.height + 2 * pad, tpl.width + 2 * pad, CV_8UC1);
    tpl.model_image.copyTo(target(cv::Rect(pad, pad, tpl.width, tpl.height)));

    MatchResult res = matcher.match(target, tpl);

    EXPECT_TRUE(res.valid);
    EXPECT_GT(res.score, 0.85);
    EXPECT_NEAR(res.u_px, tpl.center_u + pad, 2.0);
    EXPECT_NEAR(res.v_px, tpl.center_v + pad, 2.0);

    // Multi-ring discrimination test:
    // If target only has the outermost single circle (missing inner concentric details)
    auto single_ring = create_test_concentric_circles({40.0});
    VisionTemplate single_tpl = raster_gen.generate_object_template(single_ring);
    cv::Mat target_single = cv::Mat::zeros(tpl.height + 2 * pad, tpl.width + 2 * pad, CV_8UC1);
    single_tpl.model_image.copyTo(target_single(cv::Rect(pad, pad, single_tpl.width, single_tpl.height)));

    MatchResult res_single = matcher.match(target_single, tpl);

    // Score should be substantially lower because the two inner concentric rings are completely missing
    EXPECT_LT(res_single.score, 0.65);
}

} // namespace glue
