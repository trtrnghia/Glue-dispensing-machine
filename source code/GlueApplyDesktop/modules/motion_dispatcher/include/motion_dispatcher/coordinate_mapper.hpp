#pragma once

#include "shared_types/geometry_types.hpp"
#include "shared_types/vision_types.hpp"
#include "shared_types/dispense_path.hpp"
#include "shared_types/coordinate_transform.hpp"
#include <vector>
#include <opencv2/core.hpp>

namespace glue {

class CoordinateMapper {
public:
    CoordinateMapper() = default;

    // Transform a single 2D CAD point to 2D Robot coordinates
    static Point2D cad_to_robot(const Point2D& p_cad,
                                const VisionTemplate& tpl,
                                const MatchResult& match,
                                const cv::Mat& H_cam_robot);

    // Transform an entire 3D DispensePath (whose x, y are local CAD) to Robot coordinates
    // Output path has x, y in Robot machine mm, z = 0 (z_work applied during G-code generation)
    static DispensePath transform_path_to_robot(const DispensePath& path_cad,
                                                const VisionTemplate& tpl,
                                                const MatchResult& match,
                                                const cv::Mat& H_cam_robot);

    // Transform a collection of DispensePaths to Robot coordinates
    static std::vector<DispensePath> transform_paths_to_robot(const std::vector<DispensePath>& paths_cad,
                                                              const VisionTemplate& tpl,
                                                              const MatchResult& match,
                                                              const cv::Mat& H_cam_robot);

    // Estimate 3x3 Homography from 4 or more known Camera pixel -> Robot mm correspondences
    static cv::Mat calibrate_cam_robot(const std::vector<Point2D>& cam_pts,
                                       const std::vector<Point2D>& robot_pts);
};

} // namespace glue

