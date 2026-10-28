#pragma once

#include "geometry_types.hpp"
#include <string>
#include <vector>

namespace glue {

struct DispensePath {
    std::string id = "path_001";
    std::vector<DispenseSegment> segments;
    double feed_rate_override = 0.0; // 0 means use global motion config feed rate

    double total_length_mm() const {
        double len = 0.0;
        for (const auto& seg : segments) {
            len += seg.length_mm();
        }
        return len;
    }

    std::vector<Point3D> to_polyline_3d() const {
        std::vector<Point3D> pts;
        for (const auto& seg : segments) {
            if (seg.samples.size() >= 2) {
                if (pts.empty()) {
                    pts.push_back(seg.samples.front());
                } else if (!pts.back().approx_equals(seg.samples.front())) {
                    pts.push_back(seg.samples.front());
                }
                for (size_t i = 1; i < seg.samples.size(); ++i) {
                    pts.push_back(seg.samples[i]);
                }
            } else {
                if (pts.empty() || !pts.back().approx_equals(seg.start)) {
                    pts.push_back(seg.start);
                }
                pts.push_back(seg.end);
            }
        }
        return pts;
    }

    std::vector<Point2D> to_polyline_2d() const {
        std::vector<Point2D> pts;
        auto pts3 = to_polyline_3d();
        pts.reserve(pts3.size());
        for (const auto& p : pts3) {
            pts.push_back({p.x, p.y});
        }
        return pts;
    }
};

} // namespace glue

