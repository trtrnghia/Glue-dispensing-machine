#pragma once

#include "matching_pathplanning/common/types.hpp"
#include "matching_pathplanning/common/status.hpp"
#include "matching_pathplanning/detection/detector.hpp"
#include "matching_pathplanning/detection/contour_detector.hpp"
#include "matching_pathplanning/matching/matcher.hpp"
#include "matching_pathplanning/matching/template_matcher.hpp"
#include "matching_pathplanning/path_planning/path_planner.hpp"
#include "matching_pathplanning/path_planning/dispensing_planner.hpp"

#include <memory>
#include <span>

namespace glue {

struct PipelineConfig {
    detection::DetectorConfig detector_config;
    matching::MatcherConfig matcher_config;
    path_planning::PlanningConfig planning_config;
};

// Facade / Orchestrator for Detection -> Matching -> Path Planning pipeline
class MatchingPathPlanningPipeline {
public:
    MatchingPathPlanningPipeline();
    ~MatchingPathPlanningPipeline();

    common::Status initialize(const PipelineConfig& config);

    common::Status run(std::span<const uint8_t> image_data,
                       int width,
                       int height,
                       int channels,
                       common::DispenseTrajectory& output_trajectory);

    // Direct access to individual components
    detection::IDetector* detector() noexcept { return detector_.get(); }
    matching::IMatcher* matcher() noexcept { return matcher_.get(); }
    path_planning::IPathPlanner* planner() noexcept { return planner_.get(); }

private:
    std::unique_ptr<detection::IDetector> detector_;
    std::unique_ptr<matching::IMatcher> matcher_;
    std::unique_ptr<path_planning::IPathPlanner> planner_;
    bool initialized_{false};
};

} // namespace glue
