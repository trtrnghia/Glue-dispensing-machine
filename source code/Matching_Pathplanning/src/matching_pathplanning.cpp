#include "matching_pathplanning/matching_pathplanning.hpp"

namespace glue {

MatchingPathPlanningPipeline::MatchingPathPlanningPipeline()
    : detector_(std::make_unique<detection::ContourDetector>()),
      matcher_(std::make_unique<matching::TemplateMatcher>()),
      planner_(std::make_unique<path_planning::DispensingPlanner>()) {}

MatchingPathPlanningPipeline::~MatchingPathPlanningPipeline() = default;

common::Status MatchingPathPlanningPipeline::initialize(const PipelineConfig& config) {
    if (auto status = detector_->initialize(config.detector_config); !status.ok()) {
        return status;
    }
    if (auto status = matcher_->initialize(config.matcher_config); !status.ok()) {
        return status;
    }
    if (auto status = planner_->initialize(config.planning_config); !status.ok()) {
        return status;
    }

    initialized_ = true;
    return common::Status::success();
}

common::Status MatchingPathPlanningPipeline::run(std::span<const uint8_t> image_data,
                                                int width,
                                                int height,
                                                int channels,
                                                common::DispenseTrajectory& output_trajectory) {
    if (!initialized_) {
        return common::Status::error(common::StatusCode::InvalidInput, "Pipeline not initialized");
    }

    // Step 1: Detect candidate regions and contours
    std::vector<common::DetectionResult> detections;
    if (auto s = detector_->detect(image_data, width, height, channels, detections); !s.ok()) {
        return s;
    }

    if (detections.empty()) {
        return common::Status::error(common::StatusCode::DetectionFailed, "No object detected");
    }

    // Step 2: Match template and estimate pose
    std::vector<common::MatchResult> matches;
    common::Rect2D roi = detections.front().bounding_box;
    if (auto s = matcher_->match(image_data, width, height, channels, roi, matches); !s.ok()) {
        return s;
    }

    if (matches.empty()) {
        return common::Status::error(common::StatusCode::MatchingFailed, "No match found");
    }

    // Step 3: Plan dispensing path from detected contour and matched pose
    const auto& best_match = matches.front();
    const auto& contour = detections.front().contour_points;

    return planner_->planFromContour(contour, best_match.pose, output_trajectory);
}

} // namespace glue
