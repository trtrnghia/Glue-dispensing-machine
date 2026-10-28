#pragma once

#include "matching_pathplanning/path_planning/path_planner.hpp"

namespace glue::path_planning {

class DispensingPlanner : public IPathPlanner {
public:
    DispensingPlanner();
    ~DispensingPlanner() override;

    common::Status initialize(const PlanningConfig& config) override;
    common::Status planFromContour(const std::vector<common::Point2D>& contour_points,
                                   const common::Pose2D& target_pose,
                                   common::DispenseTrajectory& trajectory) override;
    common::Status planFromCAD(const std::vector<common::DispenseWaypoint>& nominal_path,
                               const common::Pose2D& target_pose,
                               common::DispenseTrajectory& trajectory) override;

private:
    PlanningConfig config_{};
    bool initialized_{false};
};

} // namespace glue::path_planning
