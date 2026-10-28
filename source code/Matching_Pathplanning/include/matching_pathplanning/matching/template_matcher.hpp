#pragma once

#include "matching_pathplanning/matching/matcher.hpp"

namespace glue::matching {

class TemplateMatcher : public IMatcher {
public:
    TemplateMatcher();
    ~TemplateMatcher() override;

    common::Status initialize(const MatcherConfig& config) override;
    common::Status loadTemplate(const std::string& template_path) override;
    common::Status match(std::span<const uint8_t> scene_image_data,
                         int width,
                         int height,
                         int channels,
                         const common::Rect2D& search_roi,
                         std::vector<common::MatchResult>& matches) override;

private:
    MatcherConfig config_{};
    std::string current_template_path_{};
    bool initialized_{false};
};

} // namespace glue::matching
