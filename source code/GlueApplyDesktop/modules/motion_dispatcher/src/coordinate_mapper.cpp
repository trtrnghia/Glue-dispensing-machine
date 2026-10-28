#include "motion_dispatcher/coordinate_mapper.hpp"
#include "shared_types/error_types.hpp"
#include "shared_types/logger.hpp"
#include <opencv2/calib3d.hpp>

namespace glue {

Point2D CoordinateMapper::cad_to_robot(const Point2D& p_cad,
                                       const VisionTemplate& tpl,
                                       const MatchResult& match,
                                       const cv::Mat& H_cam_robot) {
    if (!match.valid) {
        throw MatchRejectedError("Cannot map coordinates: match result is marked invalid");
    }
    return CoordinateTransform::cad_local_to_robot_mm(p_cad, tpl, match, H_cam_robot);
}

DispensePath CoordinateMapper::transform_path_to_robot(const DispensePath& path_cad,
                                                       const VisionTemplate& tpl,
                                                       const MatchResult& match,
                                                       const cv::Mat& H_cam_robot) {
    DispensePath path_robot;
    path_robot.id = path_cad.id;
    path_robot.feed_rate_override = path_cad.feed_rate_override;

    path_robot.segments.reserve(path_cad.segments.size());
    for (const auto& seg : path_cad.segments) {
        DispenseSegment r_seg;
        r_seg.type = seg.type;

        Point2D s_rob = cad_to_robot({seg.start.x, seg.start.y}, tpl, match, H_cam_robot);
        Point2D e_rob = cad_to_robot({seg.end.x, seg.end.y}, tpl, match, H_cam_robot);
        r_seg.start = Point3D(s_rob.x, s_rob.y, 0.0);
        r_seg.end = Point3D(e_rob.x, e_rob.y, 0.0);

        r_seg.samples.reserve(seg.samples.size());
        for (const auto& pt : seg.samples) {
            Point2D p_rob = cad_to_robot({pt.x, pt.y}, tpl, match, H_cam_robot);
            r_seg.samples.emplace_back(p_rob.x, p_rob.y, 0.0);
        }

        path_robot.segments.push_back(std::move(r_seg));
    }

    return path_robot;
}

std::vector<DispensePath> CoordinateMapper::transform_paths_to_robot(const std::vector<DispensePath>& paths_cad,
                                                                     const VisionTemplate& tpl,
                                                                     const MatchResult& match,
                                                                     const cv::Mat& H_cam_robot) {
    std::vector<DispensePath> result;
    result.reserve(paths_cad.size());
    for (const auto& p : paths_cad) {
        result.push_back(transform_path_to_robot(p, tpl, match, H_cam_robot));
    }
    GLUE_LOG_INFO("CoordinateMapper", "Transformed " + std::to_string(result.size()) + 
                  " dispense paths into robot machine coordinate system");
    return result;
}

cv::Mat CoordinateMapper::calibrate_cam_robot(const std::vector<Point2D>& cam_pts,
                                              const std::vector<Point2D>& robot_pts) {
    if (cam_pts.size() < 4 || robot_pts.size() < 4 || cam_pts.size() != robot_pts.size()) {
        throw InvalidTransformError("Homography calibration requires at least 4 corresponding points");
    }

    std::vector<cv::Point2f> src, dst;
    src.reserve(cam_pts.size());
    dst.reserve(robot_pts.size());

    for (size_t i = 0; i < cam_pts.size(); ++i) {
        src.emplace_back(static_cast<float>(cam_pts[i].x), static_cast<float>(cam_pts[i].y));
        dst.emplace_back(static_cast<float>(robot_pts[i].x), static_cast<float>(robot_pts[i].y));
    }

    cv::Mat H = cv::findHomography(src, dst, 0);
    if (H.empty()) {
        throw InvalidTransformError("Failed to calculate homography from correspondence points");
    }

    return H;
}

} // namespace glue

