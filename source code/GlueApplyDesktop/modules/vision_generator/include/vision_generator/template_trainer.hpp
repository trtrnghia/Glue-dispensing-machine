#pragma once

#include "shared_types/vision_types.hpp"
#include <vector>
#include <opencv2/core.hpp>

namespace glue {

struct TrainerOptions {
    int pyramid_levels = 3;
    int max_features_per_level = 150;
    double min_gradient_magnitude = 30.0;
};

class TemplateTrainer {
public:
    explicit TemplateTrainer(const TrainerOptions& options = TrainerOptions())
        : options_(options) {}

    bool train(VisionTemplate& tpl) const;

private:
    TrainerOptions options_;

    TemplatePyramidLevel extract_level_features(const cv::Mat& gray_img,
                                               int level,
                                               double scale,
                                               double center_u,
                                               double center_v) const;
};

} // namespace glue
