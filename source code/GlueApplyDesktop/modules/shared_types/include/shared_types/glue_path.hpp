#pragma once

#include "geometry_types.hpp"
#include "projection_view.hpp"
#include "vision_types.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace glue {

enum class Winding { Open = 0, CCW = 1, CW = -1 };

inline const char* winding_to_string(Winding w) {
    switch (w) {
        case Winding::CCW: return "CCW";
        case Winding::CW:  return "CW";
        default:           return "open";
    }
}

// A glue path in the 2D plane of the selected projection view (units: mm).
// Only the three things needed for vision matching are kept: points, center, direction.
struct GluePath {
    std::string id;
    bool closed = false;
    std::vector<Point2D> points;      // ordered travel points; closed paths end on their first point

    // --- derived by compute_metrics() ---
    Point2D center;                   // area centroid (closed) or length-weighted centroid (open)
    double length_mm = 0.0;
    double angle_deg = 0.0;           // principal-axis orientation in [-90, 90)
    double start_tangent_deg = 0.0;   // travel direction at the first point, (-180, 180]
    Winding winding = Winding::Open;  // travel direction of closed paths

    void compute_metrics();
    void reverse() {
        std::reverse(points.begin(), points.end());
        compute_metrics();
    }
};

inline void GluePath::compute_metrics() {
    length_mm = 0.0;
    center = {};
    angle_deg = 0.0;
    start_tangent_deg = 0.0;
    winding = Winding::Open;

    const size_t n = points.size();
    if (n == 0) return;
    center = points.front();
    if (n == 1) return;

    const bool add_closing = closed && !points.back().approx_equals(points.front(), 1e-6);
    const size_t seg_count = (n - 1) + (add_closing ? 1 : 0);
    auto seg = [&](size_t i, Point2D& a, Point2D& b) {
        a = points[i];
        b = (i + 1 < n) ? points[i + 1] : points.front();
    };

    double lx = 0.0, ly = 0.0;           // length-weighted centroid accumulators
    double area2 = 0.0, ax = 0.0, ay = 0.0;  // shoelace accumulators
    bool tangent_found = false;
    for (size_t i = 0; i < seg_count; ++i) {
        Point2D a, b;
        seg(i, a, b);
        const double dx = b.x - a.x, dy = b.y - a.y;
        const double l = std::hypot(dx, dy);
        length_mm += l;
        lx += l * (a.x + b.x) * 0.5;
        ly += l * (a.y + b.y) * 0.5;
        const double cr = a.x * b.y - b.x * a.y;
        area2 += cr;
        ax += (a.x + b.x) * cr;
        ay += (a.y + b.y) * cr;
        if (!tangent_found && l > 1e-9) {
            start_tangent_deg = std::atan2(dy, dx) * 180.0 / PI;
            tangent_found = true;
        }
    }

    if (closed && std::abs(area2) > 1e-9) {
        center = {ax / (3.0 * area2), ay / (3.0 * area2)};
        winding = (area2 > 0.0) ? Winding::CCW : Winding::CW;
    } else if (length_mm > 1e-12) {
        center = {lx / length_mm, ly / length_mm};
    }

    // Exact second moments of the polyline about its center -> principal axis angle
    double sxx = 0.0, syy = 0.0, sxy = 0.0;
    for (size_t i = 0; i < seg_count; ++i) {
        Point2D a, b;
        seg(i, a, b);
        const double ux = a.x - center.x, uy = a.y - center.y;
        const double vx = b.x - a.x, vy = b.y - a.y;
        const double l = std::hypot(vx, vy);
        sxx += l * (ux * ux + ux * vx + vx * vx / 3.0);
        syy += l * (uy * uy + uy * vy + vy * vy / 3.0);
        sxy += l * (ux * uy + 0.5 * (ux * vy + uy * vx) + vx * vy / 3.0);
    }
    double ang = 0.5 * std::atan2(2.0 * sxy, sxx - syy) * 180.0 / PI;  // (-90, 90]
    if (ang >= 90.0 - 1e-9) ang -= 180.0;
    if (std::abs(ang) < 1e-9) ang = 0.0;
    angle_deg = ang;
}

// Export container: the selected projection view + its glue paths.
struct GluePathSet {
    StdView view = StdView::Top;
    double depth_mm = 0.0;            // plane position along the view normal
    std::string source_file;
    std::vector<GluePath> paths;

    static double r4(double v) { return std::round(v * 1e4) / 1e4; }

    nlohmann::json to_json(const VisionTemplate* tpl = nullptr) const {
        using nlohmann::json;
        const WorkingFace f = std_view_frame(view);
        json j;
        j["format"] = "glue_paths/v1";
        j["units"] = "mm";
        if (!source_file.empty()) j["source_file"] = source_file;
        j["view"] = {
            {"name", std_view_key(view)},
            {"normal", {f.normal.x, f.normal.y, f.normal.z}},
            {"axis_x", {f.axis_x.x, f.axis_x.y, f.axis_x.z}},
            {"axis_y", {f.axis_y.x, f.axis_y.y, f.axis_y.z}},
            {"depth_mm", r4(depth_mm)}};

        if (tpl && tpl->width > 0) {
            j["template_ref"] = {
                {"width_px", tpl->width},
                {"height_px", tpl->height},
                {"pixels_per_mm", tpl->pixels_per_mm},
                {"padding_px", tpl->padding_px},
                {"origin_pixel", {r4(tpl->center_u), r4(tpl->center_v)}},
                {"cad_bounds", {
                    {"min_x", r4(tpl->cad_min_x)},
                    {"max_x", r4(tpl->cad_max_x)},
                    {"min_y", r4(tpl->cad_min_y)},
                    {"max_y", r4(tpl->cad_max_y)}
                }}
            };
        }

        json jp = json::array();
        for (const auto& p : paths) {
            json pts_mm = json::array();
            json pts_px = json::array();
            for (const auto& q : p.points) {
                pts_mm.push_back({r4(q.x), r4(q.y)});
                if (tpl && tpl->width > 0) {
                    double u = (q.x - tpl->cad_min_x) * tpl->pixels_per_mm + tpl->padding_px;
                    double v = (tpl->cad_max_y - q.y) * tpl->pixels_per_mm + tpl->padding_px;
                    pts_px.push_back({r4(u), r4(v)});
                }
            }

            json path_obj = {
                {"id", p.id},
                {"closed", p.closed},
                {"center", {r4(p.center.x), r4(p.center.y)}},
                {"center_mm", {r4(p.center.x), r4(p.center.y)}},
                {"direction", {{"angle_deg", r4(p.angle_deg)},
                               {"principal_angle_deg", r4(p.angle_deg)},
                               {"start_tangent_deg", r4(p.start_tangent_deg)},
                               {"winding", winding_to_string(p.winding)}}},
                {"length_mm", r4(p.length_mm)},
                {"points", pts_mm},
                {"points_mm", std::move(pts_mm)}
            };

            if (tpl && tpl->width > 0) {
                double cu = (p.center.x - tpl->cad_min_x) * tpl->pixels_per_mm + tpl->padding_px;
                double cv = (tpl->cad_max_y - p.center.y) * tpl->pixels_per_mm + tpl->padding_px;
                path_obj["center_px"] = {r4(cu), r4(cv)};
                path_obj["points_px"] = std::move(pts_px);
            }

            jp.push_back(std::move(path_obj));
        }
        j["paths"] = std::move(jp);
        return j;
    }

    // One row per point - easy to import in vision / PLC software.
    std::string to_csv(const VisionTemplate* tpl = nullptr) const {
        std::ostringstream ss;
        ss.setf(std::ios::fixed);
        ss.precision(4);
        ss << "# view=" << std_view_key(view) << ", depth_mm=" << depth_mm << ", units=mm\n";
        if (tpl && tpl->width > 0) {
            ss << "# template_w=" << tpl->width << ", template_h=" << tpl->height 
               << ", k=" << tpl->pixels_per_mm << " px/mm\n";
            ss << "path_id,closed,center_x_mm,center_y_mm,angle_deg,start_tangent_deg,winding,point_index,x_mm,y_mm,u_px,v_px\n";
        } else {
            ss << "path_id,closed,center_x_mm,center_y_mm,angle_deg,start_tangent_deg,winding,point_index,x_mm,y_mm\n";
        }

        for (const auto& p : paths) {
            for (size_t i = 0; i < p.points.size(); ++i) {
                ss << p.id << ',' << (p.closed ? 1 : 0) << ','
                   << p.center.x << ',' << p.center.y << ','
                   << p.angle_deg << ',' << p.start_tangent_deg << ',' << winding_to_string(p.winding) << ','
                   << i << ',' << p.points[i].x << ',' << p.points[i].y;
                if (tpl && tpl->width > 0) {
                    double u = (p.points[i].x - tpl->cad_min_x) * tpl->pixels_per_mm + tpl->padding_px;
                    double v = (tpl->cad_max_y - p.points[i].y) * tpl->pixels_per_mm + tpl->padding_px;
                    ss << ',' << u << ',' << v;
                }
                ss << '\n';
            }
        }
        return ss.str();
    }
};

} // namespace glue
