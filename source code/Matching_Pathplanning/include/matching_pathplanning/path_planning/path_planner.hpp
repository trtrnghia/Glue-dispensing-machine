#pragma once

#include "matching_pathplanning/common/types.hpp"
#include "matching_pathplanning/common/status.hpp"

#include <vector>

namespace glue::path_planning {

struct PlanningConfig {
    double dispensing_height_z{2.0};     // mm
    double travel_height_z{10.0};        // mm
    double dispensing_feed_rate{1200.0}; // mm/min
    double travel_feed_rate{3000.0};     // mm/min
    double corner_blend_radius{0.5};     // mm
    double glue_preflow_delay_ms{50.0};  // ms
    double glue_postflow_delay_ms{20.0}; // ms
    double offset_distance_mm{0.0};      // tool radius / dispensing line offset
};

class IPathPlanner {
public:
    virtual ~IPathPlanner() = default;

    virtual common::Status initialize(const PlanningConfig& config) = 0;
    virtual common::Status planFromContour(const std::vector<common::Point2D>& contour_points,
                                           const common::Pose2D& target_pose,
                                           common::DispenseTrajectory& trajectory) = 0;
    virtual common::Status planFromCAD(const std::vector<common::DispenseWaypoint>& nominal_path,
                                       const common::Pose2D& target_pose,
                                       common::DispenseTrajectory& trajectory) = 0;
};

} // namespace glue::path_planning
