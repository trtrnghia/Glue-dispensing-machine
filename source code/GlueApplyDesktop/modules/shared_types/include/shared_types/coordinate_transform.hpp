#pragma once

#include "geometry_types.hpp"
#include "vision_types.hpp"
#include <cmath>
#include <stdexcept>
#include <vector>
#include <opencv2/core.hpp>

namespace glue {

/**
 * CoordinateTransform
 * 
 * Manages conversions across 4 explicit reference frames:
 * 1. CAD Local Frame:
 *    Origin: C_face = (0, 0)
 *    Units: mm
 *    Axes: X_local (in-plane), Y_local (in-plane, +90 deg CCW), Z_local (outward normal)
 * 
 * 2. Template Image Frame:
 *    Origin: Top-left of template raster (0, 0)
 *    Units: pixels
 *    Axes: +u right, +v down
 *    Scale: k = pixels_per_mm
 *    Transform:
 *      u = (X_l - X_min) * k + padding
 *      v = (Y_max - Y_l) * k + padding
 *    Reference center: (center_u, center_v) corresponding to C_face (0, 0)
 * 
 * 3. Camera Image Frame:
 *    Origin: Top-left of camera sensor (0, 0)
 *    Units: pixels
 *    Axes: +u right, +v down
 *    The workpiece is located at pose: (u_match, v_match, theta_deg)
 *    Transform from Template to Camera:
 *      [du, dv]^T = [u_tpl - center_u, v_tpl - center_v]^T
 *      [u_cam, v_cam]^T = R(theta) * [du, dv]^T + [u_match, v_match]^T
 *      where theta is clockwise/counter-clockwise in image pixel frame.
 * 
 * 4. Robot/Machine Frame:
 *    Origin: Machine home / gantry origin (0, 0, 0)
 *    Units: mm
 *    Axes: +X right, +Y forward/away, +Z up
 *    Transform from Camera to Robot:
 *      [X_r, Y_r, 1]^T ~ H_cam_robot * [u_cam, v_cam, 1]^T
 */
class CoordinateTransform {
public:
    // Convert CAD local point (mm) to Template image point (pixels)
    static Point2D cad_local_to_template_px(const Point2D& p_cad, const VisionTemplate& tpl) {
        double u = (p_cad.x - tpl.cad_min_x) * tpl.pixels_per_mm + tpl.padding_px;
        double v = (tpl.cad_max_y - p_cad.y) * tpl.pixels_per_mm + tpl.padding_px;
        return {u, v};
    }

    // Convert Template image point (pixels) to CAD local point (mm)
    static Point2D template_px_to_cad_local(const Point2D& p_tpl, const VisionTemplate& tpl) {
        double x = (p_tpl.x - tpl.padding_px) / tpl.pixels_per_mm + tpl.cad_min_x;
        double y = tpl.cad_max_y - (p_tpl.y - tpl.padding_px) / tpl.pixels_per_mm;
        return {x, y};
    }

    // Map Template point (pixels) to Camera image point (pixels) given matched pose
    static Point2D template_px_to_camera_px(const Point2D& p_tpl, 
                                            const VisionTemplate& tpl, 
                                            const MatchResult& match) {
        double du = p_tpl.x - tpl.center_u;
        double dv = p_tpl.y - tpl.center_v;

        double rad = match.theta_deg * (PI / 180.0);
        double cos_t = std::cos(rad);
        double sin_t = std::sin(rad);

        // Standard 2D rotation
        double u_rot = cos_t * du - sin_t * dv;
        double v_rot = sin_t * du + cos_t * dv;

        return {u_rot * match.scale + match.u_px, v_rot * match.scale + match.v_px};
    }

    // Map CAD local point directly to Camera pixel given matched pose
    static Point2D cad_local_to_camera_px(const Point2D& p_cad,
                                          const VisionTemplate& tpl,
                                          const MatchResult& match) {
        Point2D p_tpl = cad_local_to_template_px(p_cad, tpl);
        return template_px_to_camera_px(p_tpl, tpl, match);
    }

    // Map Camera pixel (u, v) to Robot XY (mm) using H_cam_robot homography
    static Point2D camera_px_to_robot_mm(const Point2D& p_cam, const cv::Mat& H_cam_robot) {
        if (H_cam_robot.empty() || H_cam_robot.rows != 3 || H_cam_robot.cols != 3) {
            throw std::runtime_error("Invalid H_cam_robot homography matrix (must be 3x3)");
        }

        double u = p_cam.x;
        double v = p_cam.y;

        cv::Mat pt_img = (cv::Mat_<double>(3, 1) << u, v, 1.0);
        cv::Mat pt_rob = H_cam_robot * pt_img;

        double w = pt_rob.at<double>(2, 0);
        if (std::abs(w) < 1e-12) {
            throw std::runtime_error("Singular projection in camera_px_to_robot_mm (w ~ 0)");
        }

        double xr = pt_rob.at<double>(0, 0) / w;
        double yr = pt_rob.at<double>(1, 0) / w;
        return {xr, yr};
    }

    // Complete pipeline: CAD local (mm) -> Camera pixel -> Robot machine (mm)
    static Point2D cad_local_to_robot_mm(const Point2D& p_cad,
                                         const VisionTemplate& tpl,
                                         const MatchResult& match,
                                         const cv::Mat& H_cam_robot) {
        Point2D p_cam = cad_local_to_camera_px(p_cad, tpl, match);
        return camera_px_to_robot_mm(p_cam, H_cam_robot);
    }
};

} // namespace glue

