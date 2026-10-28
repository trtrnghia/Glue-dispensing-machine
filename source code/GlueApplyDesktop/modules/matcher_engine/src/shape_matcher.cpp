#include "matcher_engine/shape_matcher.hpp"
#include "shared_types/geometry_types.hpp"
#include "shared_types/logger.hpp"

#include <opencv2/imgproc.hpp>
#include <chrono>
#include <cmath>
#include <algorithm>

namespace glue {

ShapeMatcher::PreprocessedImage ShapeMatcher::preprocess(const cv::Mat& img) const {
    PreprocessedImage prep;
    if (img.channels() == 3) {
        cv::cvtColor(img, prep.gray, cv::COLOR_BGR2GRAY);
    } else {
        prep.gray = img.clone();
    }

    cv::Sobel(prep.gray, prep.gx, CV_32F, 1, 0, 3);
    cv::Sobel(prep.gray, prep.gy, CV_32F, 0, 1, 3);

    cv::magnitude(prep.gx, prep.gy, prep.mag);

    prep.nx = cv::Mat::zeros(prep.gray.size(), CV_32F);
    prep.ny = cv::Mat::zeros(prep.gray.size(), CV_32F);

    for (int y = 0; y < prep.gray.rows; ++y) {
        const float* p_mag = prep.mag.ptr<float>(y);
        const float* p_gx = prep.gx.ptr<float>(y);
        const float* p_gy = prep.gy.ptr<float>(y);
        float* p_nx = prep.nx.ptr<float>(y);
        float* p_ny = prep.ny.ptr<float>(y);

        for (int x = 0; x < prep.gray.cols; ++x) {
            float m = p_mag[x];
            if (m > 1e-3f) {
                float inv_m = 1.0f / m;
                p_nx[x] = p_gx[x] * inv_m;
                p_ny[x] = p_gy[x] * inv_m;
            }
        }
    }

    return prep;
}

namespace {

struct RotatedFeature {
    float rdx;
    float rdy;
    float rnx;
    float rny;
    float weight;
};

inline std::vector<RotatedFeature> precalculate_rotated_features(const std::vector<TemplateFeature>& features,
                                                                 double cos_t, double sin_t) {
    std::vector<RotatedFeature> rot;
    rot.reserve(features.size());
    for (const auto& feat : features) {
        rot.push_back({
            static_cast<float>(cos_t * feat.dx - sin_t * feat.dy),
            static_cast<float>(sin_t * feat.dx + cos_t * feat.dy),
            static_cast<float>(cos_t * feat.nx - sin_t * feat.ny),
            static_cast<float>(sin_t * feat.nx + cos_t * feat.ny),
            static_cast<float>(feat.weight)
        });
    }
    return rot;
}

inline double evaluate_rotated_features(int rows, int cols,
                                        const cv::Mat& prep_nx,
                                        const cv::Mat& prep_ny,
                                        const std::vector<RotatedFeature>& rot_feats,
                                        double u, double v) {
    if (rot_feats.empty()) return 0.0;

    double score_sum = 0.0;
    int valid_features = 0;

    for (const auto& rf : rot_feats) {
        double px = u + rf.rdx;
        double py = v + rf.rdy;
        int iu = static_cast<int>(px >= 0.0 ? px + 0.5 : px - 0.5);
        int iv = static_cast<int>(py >= 0.0 ? py + 0.5 : py - 0.5);

        if (iu >= 0 && iu < cols && iv >= 0 && iv < rows) {
            const float* nx_row = prep_nx.ptr<float>(iv);
            const float* ny_row = prep_ny.ptr<float>(iv);

            float inx = nx_row[iu];
            float iny = ny_row[iu];

            float dot = inx * rf.rnx + iny * rf.rny;
            if (dot > 0.0f) {
                score_sum += dot * rf.weight;
            }
            valid_features++;
        }
    }

    if (valid_features < static_cast<int>(rot_feats.size() * 0.4)) {
        return 0.0; // Out of view or severely clipped
    }

    return score_sum / rot_feats.size();
}

} // anonymous namespace

double ShapeMatcher::evaluate_pose(const PreprocessedImage& prep,
                                   const TemplatePyramidLevel& level,
                                   double u, double v, double cos_t, double sin_t) const {
    auto rot_feats = precalculate_rotated_features(level.features, cos_t, sin_t);
    return evaluate_rotated_features(prep.gray.rows, prep.gray.cols, prep.nx, prep.ny, rot_feats, u, v);
}

MatchResult ShapeMatcher::match(const cv::Mat& target_image, const VisionTemplate& tpl) const {
    auto t_start = std::chrono::high_resolution_clock::now();
    MatchResult result;

    if (target_image.empty() || tpl.levels.empty()) {
        result.valid = false;
        result.status_message = "Empty target image or empty template";
        return result;
    }

    // Determine coarse pyramid level
    int coarse_lvl_idx = std::min(options_.coarse_pyramid_level, static_cast<int>(tpl.levels.size()) - 1);
    const auto& coarse_tpl = tpl.levels[coarse_lvl_idx];
    const auto& fine_tpl = tpl.levels[0];

    // Build target image pyramid
    std::vector<cv::Mat> target_pyramid;
    target_pyramid.push_back(target_image);
    for (int i = 0; i < coarse_lvl_idx; ++i) {
        cv::Mat down;
        cv::pyrDown(target_pyramid.back(), down);
        target_pyramid.push_back(down);
    }

    // Preprocess coarse level
    PreprocessedImage coarse_prep = preprocess(target_pyramid[coarse_lvl_idx]);

    // 1. Coarse search over angle and position
    std::vector<CandidatePose> candidates;
    candidates.reserve(512);

    double coarse_scale = coarse_tpl.scale; // e.g. 0.25
    int step_px = 3;

    int min_u = 10;
    int max_u = coarse_prep.gray.cols - 10;
    int min_v = 10;
    int max_v = coarse_prep.gray.rows - 10;

    double deg_start = options_.angle_min_deg;
    double deg_end = options_.angle_max_deg;
    double deg_step = options_.angle_step_coarse_deg;

    for (double deg = deg_start; deg < deg_end; deg += deg_step) {
        double rad = deg * (PI / 180.0);
        double cos_t = std::cos(rad);
        double sin_t = std::sin(rad);

        // Precompute rotated template features for this candidate angle ONCE
        auto rot_coarse = precalculate_rotated_features(coarse_tpl.features, cos_t, sin_t);

        for (int v = min_v; v < max_v; v += step_px) {
            for (int u = min_u; u < max_u; u += step_px) {
                double score = evaluate_rotated_features(coarse_prep.gray.rows, coarse_prep.gray.cols, coarse_prep.nx, coarse_prep.ny, rot_coarse, u, v);
                if (score >= options_.min_candidate_score) {
                    candidates.push_back({static_cast<double>(u), static_cast<double>(v), deg, score});
                }
            }
        }
    }

    // Sort coarse candidates descending by score
    std::sort(candidates.begin(), candidates.end(), [](const CandidatePose& a, const CandidatePose& b) {
        return a.score > b.score;
    });

    if (candidates.empty()) {
        auto t_end = std::chrono::high_resolution_clock::now();
        result.match_time_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
        result.valid = false;
        result.score = 0.0;
        result.status_message = "No candidates found above coarse threshold";
        return result;
    }

    // 2. Fine search on Level 0
    PreprocessedImage fine_prep = preprocess(target_pyramid[0]);

    CandidatePose best_pose{0.0, 0.0, 0.0, 0.0};
    double down_ratio = 1.0 / coarse_scale;

    size_t eval_count = std::min(candidates.size(), static_cast<size_t>(options_.top_candidates_count));
    for (size_t i = 0; i < eval_count; ++i) {
        double center_u0 = candidates[i].u * down_ratio;
        double center_v0 = candidates[i].v * down_ratio;
        double base_deg = candidates[i].theta_deg;

        // Search around coarse peak
        double delta_deg = options_.angle_step_coarse_deg;
        double fine_step = options_.angle_step_fine_deg;

        for (double ddeg = -delta_deg; ddeg <= delta_deg + 1e-4; ddeg += fine_step) {
            double cur_deg = base_deg + ddeg;
            if (cur_deg < 0.0) cur_deg += 360.0;
            if (cur_deg >= 360.0) cur_deg -= 360.0;

            double rad = cur_deg * (PI / 180.0);
            double cos_t = std::cos(rad);
            double sin_t = std::sin(rad);

            // Precompute fine rotated features for this candidate fine angle ONCE
            auto rot_fine = precalculate_rotated_features(fine_tpl.features, cos_t, sin_t);

            double fine_win = std::max(down_ratio, (step_px * down_ratio) * 0.5 + 1.0);
            for (double dv = -fine_win; dv <= fine_win; dv += 1.0) {
                for (double du = -fine_win; du <= fine_win; du += 1.0) {
                    double u = center_u0 + du;
                    double v = center_v0 + dv;

                    double fine_score = evaluate_rotated_features(fine_prep.gray.rows, fine_prep.gray.cols, fine_prep.nx, fine_prep.ny, rot_fine, u, v);
                    if (fine_score > best_pose.score) {
                        best_pose = {u, v, cur_deg, fine_score};
                    }
                }
            }
        }
    }

    // 3. Subpixel refinement around best_pose
    if (best_pose.score > 0.0) {
        double rad = best_pose.theta_deg * (PI / 180.0);
        double cos_t = std::cos(rad);
        double sin_t = std::sin(rad);

        // Precompute fine rotated features at best angle ONCE
        auto rot_fine_best = precalculate_rotated_features(fine_tpl.features, cos_t, sin_t);

        double s0 = best_pose.score;
        double s_ux = evaluate_rotated_features(fine_prep.gray.rows, fine_prep.gray.cols, fine_prep.nx, fine_prep.ny, rot_fine_best, best_pose.u + 1.0, best_pose.v);
        double s_un = evaluate_rotated_features(fine_prep.gray.rows, fine_prep.gray.cols, fine_prep.nx, fine_prep.ny, rot_fine_best, best_pose.u - 1.0, best_pose.v);

        double denom_u = 2.0 * (2.0 * s0 - s_ux - s_un);
        if (std::abs(denom_u) > 1e-4) {
            double du = (s_ux - s_un) / denom_u;
            if (std::abs(du) < 1.0) best_pose.u += du;
        }

        double s_vx = evaluate_rotated_features(fine_prep.gray.rows, fine_prep.gray.cols, fine_prep.nx, fine_prep.ny, rot_fine_best, best_pose.u, best_pose.v + 1.0);
        double s_vn = evaluate_rotated_features(fine_prep.gray.rows, fine_prep.gray.cols, fine_prep.nx, fine_prep.ny, rot_fine_best, best_pose.u, best_pose.v - 1.0);

        double denom_v = 2.0 * (2.0 * s0 - s_vx - s_vn);
        if (std::abs(denom_v) > 1e-4) {
            double dv = (s_vx - s_vn) / denom_v;
            if (std::abs(dv) < 1.0) best_pose.v += dv;
        }
    }

    auto t_end = std::chrono::high_resolution_clock::now();
    result.match_time_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    result.score = best_pose.score;
    result.u_px = best_pose.u;
    result.v_px = best_pose.v;
    result.theta_deg = best_pose.theta_deg;
    result.scale = 1.0;
    result.valid = (best_pose.score > 0.0);
    result.status_message = "Match computed successfully";

    GLUE_LOG_INFO("ShapeMatcher", result.to_string());
    return result;
}

} // namespace glue

