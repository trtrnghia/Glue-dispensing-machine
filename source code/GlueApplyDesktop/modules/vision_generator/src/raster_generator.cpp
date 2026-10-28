#include "vision_generator/raster_generator.hpp"
#include "shared_types/logger.hpp"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>

namespace glue {
namespace {

// Zhang-Suen morphological thinning to guarantee a strict 1-pixel skeleton like cv::Canny
void zhang_suen_thinning(cv::Mat& img) {
    if (img.empty() || img.type() != CV_8UC1) return;

    std::vector<cv::Point> to_zero_1;
    std::vector<cv::Point> to_zero_2;
    to_zero_1.reserve(img.rows * 4);
    to_zero_2.reserve(img.rows * 4);

    while (true) {
        to_zero_1.clear();
        // Step 1
        for (int y = 1; y < img.rows - 1; ++y) {
            const uchar* p_above = img.ptr<uchar>(y - 1);
            const uchar* p_curr  = img.ptr<uchar>(y);
            const uchar* p_below = img.ptr<uchar>(y + 1);

            for (int x = 1; x < img.cols - 1; ++x) {
                if (p_curr[x] == 0) continue;

                uchar p2 = (p_above[x] > 0);
                uchar p3 = (p_above[x + 1] > 0);
                uchar p4 = (p_curr[x + 1] > 0);
                uchar p5 = (p_below[x + 1] > 0);
                uchar p6 = (p_below[x] > 0);
                uchar p7 = (p_below[x - 1] > 0);
                uchar p8 = (p_curr[x - 1] > 0);
                uchar p9 = (p_above[x - 1] > 0);

                int B = p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9;
                if (B < 2 || B > 6) continue;

                int A = (p2 == 0 && p3 == 1) + (p3 == 0 && p4 == 1) +
                        (p4 == 0 && p5 == 1) + (p5 == 0 && p6 == 1) +
                        (p6 == 0 && p7 == 1) + (p7 == 0 && p8 == 1) +
                        (p8 == 0 && p9 == 1) + (p9 == 0 && p2 == 1);
                if (A != 1) continue;

                if (p2 * p4 * p6 != 0) continue;
                if (p4 * p6 * p8 != 0) continue;

                to_zero_1.emplace_back(x, y);
            }
        }

        for (const auto& pt : to_zero_1) {
            img.ptr<uchar>(pt.y)[pt.x] = 0;
        }

        to_zero_2.clear();
        // Step 2
        for (int y = 1; y < img.rows - 1; ++y) {
            const uchar* p_above = img.ptr<uchar>(y - 1);
            const uchar* p_curr  = img.ptr<uchar>(y);
            const uchar* p_below = img.ptr<uchar>(y + 1);

            for (int x = 1; x < img.cols - 1; ++x) {
                if (p_curr[x] == 0) continue;

                uchar p2 = (p_above[x] > 0);
                uchar p3 = (p_above[x + 1] > 0);
                uchar p4 = (p_curr[x + 1] > 0);
                uchar p5 = (p_below[x + 1] > 0);
                uchar p6 = (p_below[x] > 0);
                uchar p7 = (p_below[x - 1] > 0);
                uchar p8 = (p_curr[x - 1] > 0);
                uchar p9 = (p_above[x - 1] > 0);

                int B = p2 + p3 + p4 + p5 + p6 + p7 + p8 + p9;
                if (B < 2 || B > 6) continue;

                int A = (p2 == 0 && p3 == 1) + (p3 == 0 && p4 == 1) +
                        (p4 == 0 && p5 == 1) + (p5 == 0 && p6 == 1) +
                        (p6 == 0 && p7 == 1) + (p7 == 0 && p8 == 1) +
                        (p8 == 0 && p9 == 1) + (p9 == 0 && p2 == 1);
                if (A != 1) continue;

                if (p2 * p4 * p8 != 0) continue;
                if (p2 * p6 * p8 != 0) continue;

                to_zero_2.emplace_back(x, y);
            }
        }

        for (const auto& pt : to_zero_2) {
            img.ptr<uchar>(pt.y)[pt.x] = 0;
        }

        if (to_zero_1.empty() && to_zero_2.empty()) {
            break;
        }
    }
}

} // namespace

void RasterGenerator::compute_cad_bounds(const std::vector<ProjectedSegment>& segments,
                                         double& xmin, double& xmax, double& ymin, double& ymax) const {
    xmin = 1e9;
    xmax = -1e9;
    ymin = 1e9;
    ymax = -1e9;

    for (const auto& seg : segments) {
        auto check_pt = [&](const Point2D& p) {
            if (p.x < xmin) xmin = p.x;
            if (p.x > xmax) xmax = p.x;
            if (p.y < ymin) ymin = p.y;
            if (p.y > ymax) ymax = p.y;
        };

        if (seg.samples.empty()) {
            check_pt(seg.start);
            check_pt(seg.end);
        } else {
            for (const auto& pt : seg.samples) {
                check_pt(pt);
            }
        }
    }

    if (xmin > xmax) {
        xmin = -10.0; xmax = 10.0;
        ymin = -10.0; ymax = 10.0;
    }
}

void RasterGenerator::compute_bounds_from_polylines(const std::vector<Polyline2D>& body_contours,
                                                    const std::vector<GluePath>& glue_paths,
                                                    double& xmin, double& xmax, double& ymin, double& ymax) const {
    compute_bounds_all(body_contours, {}, glue_paths, xmin, xmax, ymin, ymax);
}

void RasterGenerator::compute_bounds_all(const std::vector<Polyline2D>& body_contours,
                                        const std::vector<ProjectedFacet>& facets,
                                        const std::vector<GluePath>& glue_paths,
                                        double& xmin, double& xmax, double& ymin, double& ymax) const {
    xmin = 1e9;
    xmax = -1e9;
    ymin = 1e9;
    ymax = -1e9;

    auto check_pt = [&](const Point2D& p) {
        if (p.x < xmin) xmin = p.x;
        if (p.x > xmax) xmax = p.x;
        if (p.y < ymin) ymin = p.y;
        if (p.y > ymax) ymax = p.y;
    };

    for (const auto& poly : body_contours) {
        for (const auto& p : poly) {
            check_pt(p);
        }
    }

    for (const auto& f : facets) {
        check_pt(f.p1);
        check_pt(f.p2);
        check_pt(f.p3);
    }

    for (const auto& gp : glue_paths) {
        for (const auto& p : gp.points) {
            check_pt(p);
        }
    }

    if (xmin > xmax) {
        xmin = -10.0; xmax = 10.0;
        ymin = -10.0; ymax = 10.0;
    }
}

VisionTemplate RasterGenerator::generate_object_template(const std::vector<Polyline2D>& body_contours,
                                                        const std::vector<GluePath>& glue_paths) const {
    return generate_object_template(body_contours, {}, glue_paths);
}

VisionTemplate RasterGenerator::generate_object_template(const std::vector<Polyline2D>& body_contours,
                                                        const std::vector<ProjectedFacet>& facets,
                                                        const std::vector<GluePath>& glue_paths) const {
    VisionTemplate tpl;
    tpl.pixels_per_mm = config_.pixels_per_mm;
    tpl.padding_px = config_.padding_px;

    double xmin, xmax, ymin, ymax;
    compute_bounds_all(body_contours, facets, glue_paths, xmin, xmax, ymin, ymax);

    tpl.cad_min_x = xmin;
    tpl.cad_max_x = xmax;
    tpl.cad_min_y = ymin;
    tpl.cad_max_y = ymax;

    double k = config_.pixels_per_mm;
    int pad = config_.padding_px;

    int w = std::max(64, static_cast<int>(std::ceil((xmax - xmin) * k + 2.0 * pad)));
    int h = std::max(64, static_cast<int>(std::ceil((ymax - ymin) * k + 2.0 * pad)));

    tpl.width = w;
    tpl.height = h;

    // Origin (0,0) in template pixel coordinates
    tpl.center_u = (0.0 - xmin) * k + pad;
    tpl.center_v = (ymax - 0.0) * k + pad;

    auto to_img_pt = [&](const Point2D& p) noexcept -> cv::Point {
        return cv::Point(static_cast<int>((p.x - xmin) * k + pad + 0.5),
                         static_cast<int>((ymax - p.y) * k + pad + 0.5));
    };

    // 1. Model image for Halcon matching (CV_8UC1) - Pure black background (0)
    // In Halcon Shape-Based Matching, clean 1-pixel edges on black background guarantee
    // zero contour banding artifacts and zero double-edge gradients.
    cv::Mat model_img = cv::Mat::zeros(h, w, CV_8UC1);

    int thickness = std::max(1, config_.line_thickness_px);
    int line_type = (thickness == 1) ? cv::LINE_8 : cv::LINE_AA;

    // Draw all visible body contours (outer silhouette, inner lips, bottom recesses)
    for (const auto& poly : body_contours) {
        if (poly.size() < 2) continue;
        for (size_t i = 1; i < poly.size(); ++i) {
            cv::Point p1 = to_img_pt(poly[i - 1]);
            cv::Point p2 = to_img_pt(poly[i]);
            cv::line(model_img, p1, p2, cv::Scalar(255), thickness, line_type);
        }
    }

    // Fallback if no contours exist
    if (body_contours.empty()) {
        for (const auto& gp : glue_paths) {
            if (gp.points.size() < 2) continue;
            for (size_t i = 1; i < gp.points.size(); ++i) {
                cv::Point p1 = to_img_pt(gp.points[i - 1]);
                cv::Point p2 = to_img_pt(gp.points[i]);
                cv::line(model_img, p1, p2, cv::Scalar(255), thickness, line_type);
            }
        }
    }

    // Strict 1-pixel Canny skeletonization
    if (config_.canny_skeleton_1px) {
        zhang_suen_thinning(model_img);
    }

    if (config_.gaussian_sigma > 0.0) {
        cv::GaussianBlur(model_img, model_img, cv::Size(3, 3), config_.gaussian_sigma);
    }
    tpl.model_image = model_img;

    // 2. Color preview image (CV_8UC3) directly from the solid grayscale template with vivid green paths
    cv::Mat preview;
    cv::cvtColor(model_img, preview, cv::COLOR_GRAY2BGR);

    // Mark CAD origin (0, 0)
    cv::Point origin_pt(static_cast<int>(std::round(tpl.center_u)), static_cast<int>(std::round(tpl.center_v)));
    if (origin_pt.x >= 0 && origin_pt.x < w && origin_pt.y >= 0 && origin_pt.y < h) {
        cv::drawMarker(preview, origin_pt, cv::Scalar(100, 100, 255), cv::MARKER_CROSS, 16, 1);
        cv::putText(preview, "CAD (0,0)", cv::Point(origin_pt.x + 6, origin_pt.y - 6),
                    cv::FONT_HERSHEY_SIMPLEX, 0.4, cv::Scalar(100, 100, 255), 1, cv::LINE_AA);
    }

    // Draw glue paths in vibrant green with start & centroid markers
    for (size_t path_idx = 0; path_idx < glue_paths.size(); ++path_idx) {
        const auto& gp = glue_paths[path_idx];
        if (gp.points.size() < 2) continue;

        for (size_t i = 1; i < gp.points.size(); ++i) {
            cv::Point p1 = to_img_pt(gp.points[i - 1]);
            cv::Point p2 = to_img_pt(gp.points[i]);
            cv::line(preview, p1, p2, cv::Scalar(0, 255, 100), std::max(2, thickness + 1), cv::LINE_AA);
        }

        cv::Point start_pt = to_img_pt(gp.points.front());
        cv::circle(preview, start_pt, 5, cv::Scalar(255, 255, 0), -1, cv::LINE_AA); // Cyan start

        cv::Point center_pt = to_img_pt(gp.center);
        cv::circle(preview, center_pt, 6, cv::Scalar(0, 255, 255), -1, cv::LINE_AA); // Yellow centroid

        std::string lbl = gp.id + " (" + (gp.closed ? "Closed" : "Open") + ", " + 
                          std::to_string(static_cast<int>(gp.length_mm)) + "mm)";
        cv::putText(preview, lbl, cv::Point(center_pt.x + 8, center_pt.y + 4),
                    cv::FONT_HERSHEY_SIMPLEX, 0.45, cv::Scalar(0, 255, 255), 1, cv::LINE_AA);
    }

    tpl.preview_image = preview;

    GLUE_LOG_INFO("RasterGenerator", "Generated full object template: " + std::to_string(w) + "x" + std::to_string(h) +
                  " px | Body contours: " + std::to_string(body_contours.size()) +
                  " | Facets: " + std::to_string(facets.size()) +
                  " | Glue paths: " + std::to_string(glue_paths.size()) +
                  " | k=" + std::to_string(k) + " px/mm");

    return tpl;
}

VisionTemplate RasterGenerator::generate_raster(const std::vector<ProjectedSegment>& segments) const {
    VisionTemplate tpl;
    tpl.pixels_per_mm = config_.pixels_per_mm;
    tpl.padding_px = config_.padding_px;

    double xmin, xmax, ymin, ymax;
    compute_cad_bounds(segments, xmin, xmax, ymin, ymax);

    tpl.cad_min_x = xmin;
    tpl.cad_max_x = xmax;
    tpl.cad_min_y = ymin;
    tpl.cad_max_y = ymax;

    double k = config_.pixels_per_mm;
    int pad = config_.padding_px;

    int w = std::max(64, static_cast<int>(std::ceil((xmax - xmin) * k + 2.0 * pad)));
    int h = std::max(64, static_cast<int>(std::ceil((ymax - ymin) * k + 2.0 * pad)));

    tpl.width = w;
    tpl.height = h;

    tpl.center_u = (0.0 - xmin) * k + pad;
    tpl.center_v = (ymax - 0.0) * k + pad;

    cv::Mat img = cv::Mat::zeros(h, w, CV_8UC1);

    auto to_img_pt = [&](const Point2D& p) noexcept -> cv::Point {
        return cv::Point(static_cast<int>((p.x - xmin) * k + pad + 0.5),
                         static_cast<int>((ymax - p.y) * k + pad + 0.5));
    };

    int thickness = std::max(1, config_.line_thickness_px);
    int line_type = (thickness == 1) ? cv::LINE_8 : cv::LINE_AA;

    for (const auto& seg : segments) {
        if (seg.samples.size() >= 2) {
            for (size_t i = 1; i < seg.samples.size(); ++i) {
                cv::Point p1 = to_img_pt(seg.samples[i - 1]);
                cv::Point p2 = to_img_pt(seg.samples[i]);
                cv::line(img, p1, p2, cv::Scalar(255), thickness, line_type);
            }
        } else {
            cv::Point p1 = to_img_pt(seg.start);
            cv::Point p2 = to_img_pt(seg.end);
            cv::line(img, p1, p2, cv::Scalar(255), thickness, line_type);
        }
    }

    if (thickness == 1 || config_.canny_skeleton_1px) {
        zhang_suen_thinning(img);
    }

    if (config_.gaussian_sigma > 0.0) {
        cv::GaussianBlur(img, img, cv::Size(3, 3), config_.gaussian_sigma);
    }

    tpl.model_image = img;

    GLUE_LOG_INFO("RasterGenerator", "Generated raster template: " + std::to_string(w) + "x" + std::to_string(h) +
                  " px | Center: (" + std::to_string(tpl.center_u) + ", " + std::to_string(tpl.center_v) +
                  ") | k=" + std::to_string(k) + " px/mm");

    return tpl;
}

} // namespace glue
