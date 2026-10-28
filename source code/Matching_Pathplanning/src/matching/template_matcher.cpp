#include "matching_pathplanning/matching/template_matcher.hpp"

namespace glue::matching {

TemplateMatcher::TemplateMatcher() = default;
TemplateMatcher::~TemplateMatcher() = default;

common::Status TemplateMatcher::initialize(const MatcherConfig& config) {
    config_ = config;
    initialized_ = true;
    return common::Status::success();
}

common::Status TemplateMatcher::loadTemplate(const std::string& template_path) {
    current_template_path_ = template_path;
    return common::Status::success();
}

common::Status TemplateMatcher::match(std::span<const uint8_t> /*scene_image_data*/,
                                     int /*width*/,
                                     int /*height*/,
                                     int /*channels*/,
                                     const common::Rect2D& /*search_roi*/,
                                     std::vector<common::MatchResult>& /*matches*/) {
    if (!initialized_) {
        return common::Status::error(common::StatusCode::InvalidInput, "Matcher not initialized");
    }
    // Algorithm skeleton: Rotational template matching / pose estimation
    return common::Status::success();
}

} // namespace glue::matching
