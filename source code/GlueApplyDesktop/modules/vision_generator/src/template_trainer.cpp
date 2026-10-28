#include "vision_generator/template_trainer.hpp"
#include "shared_types/logger.hpp"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>

namespace glue {

bool TemplateTrainer::train(VisionTemplate& tpl) const {
    if (tpl.model_image.empty()) {
        GLUE_LOG_ERROR("TemplateTrainer", "Cannot train template: model_image is empty");
        return false;
    }

    tpl.levels.clear();

    cv::Mat current_img = tpl.model_image.clone();
    double current_scale = 1.0;
    double current_cu = tpl.center_u;
    double current_cv = tpl.center_v;

    for (int lvl = 0; lvl < options_.pyramid_levels; ++lvl) {
        TemplatePyramidLevel pyr_level = extract_level_features(current_img, lvl, current_scale, current_cu, current_cv);
        tpl.levels.push_back(std::move(pyr_level));

        if (lvl + 1 < options_.pyramid_levels) {
            if (current_img.cols <= 32 || current_img.rows <= 32) {
                break;
            }
            cv::pyrDown(current_img, current_img);
            current_scale *= 0.5;
            current_cu *= 0.5;
            current_cv *= 0.5;
        }
    }

    GLUE_LOG_INFO("TemplateTrainer", "Trained template with " + std::to_string(tpl.levels.size()) +
                  " pyramid levels. Level 0 features: " +
                  (tpl.levels.empty() ? "0" : std::to_string(tpl.levels[0].features.size())));

    return !tpl.levels.empty();
}

TemplatePyramidLevel TemplateTrainer::extract_level_features(const cv::Mat& gray_img,
                                                             int level,
                                                             double scale,
                                                             double center_u,
                                                             double center_v) const {
    TemplatePyramidLevel pyr_lvl;
    pyr_lvl.level = level;
    pyr_lvl.scale = scale;
    pyr_lvl.width = gray_img.cols;
    pyr_lvl.height = gray_img.rows;

    cv::Mat gx, gy;
    cv::Sobel(gray_img, gx, CV_32F, 1, 0, 3);
    cv::Sobel(gray_img, gy, CV_32F, 0, 1, 3);

    cv::Mat mag;
    cv::magnitude(gx, gy, mag);

    struct Candidate {
        int u;
        int v;
        float magnitude;
        float nx;
        float ny;
    };

    std::vector<Candidate> candidates;
    candidates.reserve(gray_img.rows * gray_img.cols / 8);

    for (int y = 1; y < gray_img.rows - 1; ++y) {
        const float* p_mag = mag.ptr<float>(y);
        const float* p_gx = gx.ptr<float>(y);
        const float* p_gy = gy.ptr<float>(y);

        for (int x = 1; x < gray_img.cols - 1; ++x) {
            float m = p_mag[x];
            if (m > options_.min_gradient_magnitude) {
                float inv_m = 1.0f / m;
                candidates.push_back({x, y, m, p_gx[x] * inv_m, p_gy[x] * inv_m});
            }
        }
    }

    if (candidates.size() <= static_cast<size_t>(options_.max_features_per_level)) {
        for (const auto& c : candidates) {
            TemplateFeature f;
            f.dx = c.u - static_cast<int>(std::round(center_u));
            f.dy = c.v - static_cast<int>(std::round(center_v));
            f.nx = c.nx;
            f.ny = c.ny;
            f.weight = 1.0;
            pyr_lvl.features.push_back(f);
        }
    } else {
        double stride = static_cast<double>(candidates.size()) / options_.max_features_per_level;
        for (int i = 0; i < options_.max_features_per_level; ++i) {
            size_t idx = static_cast<size_t>(i * stride);
            if (idx >= candidates.size()) idx = candidates.size() - 1;
            const auto& c = candidates[idx];
            TemplateFeature f;
            f.dx = c.u - static_cast<int>(std::round(center_u));
            f.dy = c.v - static_cast<int>(std::round(center_v));
            f.nx = c.nx;
            f.ny = c.ny;
            f.weight = 1.0;
            pyr_lvl.features.push_back(f);
        }
    }

    return pyr_lvl;
}

} // namespace glue
