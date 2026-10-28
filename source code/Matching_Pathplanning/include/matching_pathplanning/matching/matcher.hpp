#pragma once

#include "matching_pathplanning/common/types.hpp"
#include "matching_pathplanning/common/status.hpp"

#include <vector>
#include <string>
#include <span>

namespace glue::matching {

struct MatcherConfig {
    double min_score{0.75};
    double angle_start_deg{-180.0};
    double angle_extent_deg{360.0};
    double angle_step_deg{1.0};
    int max_matches{1};
};

class IMatcher {
public:
    virtual ~IMatcher() = default;

    virtual common::Status initialize(const MatcherConfig& config) = 0;
    virtual common::Status loadTemplate(const std::string& template_path) = 0;
    virtual common::Status match(std::span<const uint8_t> scene_image_data,
                                 int width,
                                 int height,
                                 int channels,
                                 const common::Rect2D& search_roi,
                                 std::vector<common::MatchResult>& matches) = 0;
};

} // namespace glue::matching
