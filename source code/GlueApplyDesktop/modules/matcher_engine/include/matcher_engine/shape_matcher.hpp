#pragma once

#include "shared_types/vision_types.hpp"
#include <opencv2/core.hpp>

namespace glue {

struct MatcherOptions {
    double angle_min_deg = 0.0;
    double angle_max_deg = 360.0;
    double angle_step_coarse_deg = 3.0;
    double angle_step_fine_deg = 0.5;
    int coarse_pyramid_level = 2; // Index into template pyramid levels
    int top_candidates_count = 5;
    double min_candidate_score = 0.5;
};

class ShapeMatcher {
public:
    explicit ShapeMatcher(const MatcherOptions& options = MatcherOptions())
        : options_(options) {}

    void set_options(const MatcherOptions& opts) { options_ = opts; }
    const MatcherOptions& options() const { return options_; }

    // Run coarse-to-fine shape matching against target image
    MatchResult match(const cv::Mat& target_image, const VisionTemplate& tpl) const;

private:
    MatcherOptions options_;

    struct CandidatePose {
        double u;
        double v;
        double theta_deg;
        double score;
    };

    struct PreprocessedImage {
        cv::Mat gray;
        cv::Mat gx;
        cv::Mat gy;
        cv::Mat mag;
        cv::Mat nx;
        cv::Mat ny;
    };

    PreprocessedImage preprocess(const cv::Mat& img) const;

    double evaluate_pose(const PreprocessedImage& prep,
                         const TemplatePyramidLevel& level,
                         double u, double v, double cos_t, double sin_t) const;
};

} // namespace glue

