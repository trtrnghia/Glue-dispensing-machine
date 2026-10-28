#include "cad_engine/dispense_geometry_extractor.hpp"
#include "shared_types/logger.hpp"

#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <GeomAbs_CurveType.hxx>
#include <gp_Pnt.hxx>
#include <cmath>

namespace glue {

DispenseSegment DispenseGeometryExtractor::extract_edge(const TopoDS_Edge& edge,
                                                        const WorkingFace& working_face) const {
    DispenseSegment seg;
    BRepAdaptor_Curve curve(edge);
    GeomAbs_CurveType ctype = curve.GetType();

    switch (ctype) {
        case GeomAbs_Line:
            seg.type = SegmentType::Line;
            break;
        case GeomAbs_Circle:
            seg.type = (std::abs(curve.LastParameter() - curve.FirstParameter() - 2.0 * PI) < 1e-3)
                       ? SegmentType::Circle : SegmentType::Arc;
            break;
        case GeomAbs_BSplineCurve:
        case GeomAbs_BezierCurve:
        default:
            seg.type = SegmentType::BSplineSampled;
            break;
    }

    std::vector<Point3D> sampled_pts;

    if (seg.type == SegmentType::Line) {
        gp_Pnt p1 = curve.Value(curve.FirstParameter());
        gp_Pnt p2 = curve.Value(curve.LastParameter());
        sampled_pts.push_back(Point3D(p1.X(), p1.Y(), p1.Z()));
        sampled_pts.push_back(Point3D(p2.X(), p2.Y(), p2.Z()));
    } else {
        GCPnts_QuasiUniformDeflection defl(curve, options_.deflection_mm);
        if (defl.IsDone() && defl.NbPoints() >= 2) {
            sampled_pts.reserve(defl.NbPoints());
            for (int i = 1; i <= defl.NbPoints(); ++i) {
                gp_Pnt p = defl.Value(i);
                sampled_pts.push_back(Point3D(p.X(), p.Y(), p.Z()));
            }
        } else {
            // Fallback to uniform parameter sampling
            const int fallback_samples = 20;
            double u1 = curve.FirstParameter();
            double u2 = curve.LastParameter();
            for (int i = 0; i < fallback_samples; ++i) {
                double t = static_cast<double>(i) / (fallback_samples - 1);
                gp_Pnt p = curve.Value(u1 + t * (u2 - u1));
                sampled_pts.push_back(Point3D(p.X(), p.Y(), p.Z()));
            }
        }
    }

    // Convert sampled points to local coordinates if requested
    if (options_.convert_to_local_frame) {
        for (auto& pt : sampled_pts) {
            Point2D loc = working_face.project_to_local(pt);
            pt = Point3D(loc.x, loc.y, 0.0);
        }
    }

    if (!sampled_pts.empty()) {
        seg.start = sampled_pts.front();
        seg.end = sampled_pts.back();
        seg.samples = std::move(sampled_pts);
    }

    return seg;
}

std::vector<DispensePath> DispenseGeometryExtractor::extract_paths(const std::vector<TopoDS_Edge>& edges,
                                                                   const WorkingFace& working_face) const {
    std::vector<DispenseSegment> segments;
    segments.reserve(edges.size());

    for (const auto& edge : edges) {
        if (edge.IsNull()) continue;
        try {
            DispenseSegment seg = extract_edge(edge, working_face);
            if (seg.length_mm() > 1e-4) { // Filter out degenerate zero-length segments
                segments.push_back(std::move(seg));
            }
        } catch (...) {
            // Skip non-extractable edge
        }
    }

    GLUE_LOG_INFO("DispenseGeometryExtractor", "Extracted " + std::to_string(segments.size()) + " valid segments");
    return chain_segments(segments);
}

std::vector<DispensePath> DispenseGeometryExtractor::chain_segments(const std::vector<DispenseSegment>& segments) const {
    std::vector<DispensePath> paths;
    if (segments.empty()) return paths;

    std::vector<bool> visited(segments.size(), false);
    int path_counter = 1;

    for (size_t i = 0; i < segments.size(); ++i) {
        if (visited[i]) continue;

        DispensePath current_path;
        current_path.id = "path_" + std::to_string(path_counter++);
        current_path.segments.push_back(segments[i]);
        visited[i] = true;

        Point3D current_end = segments[i].end;

        // Greedily find connected segments
        bool found_next = true;
        while (found_next) {
            found_next = false;
            double best_dist = options_.connection_tolerance_mm;
            size_t best_idx = 0;
            bool reverse_best = false;

            for (size_t j = 0; j < segments.size(); ++j) {
                if (visited[j]) continue;

                const Point3D& s_start = segments[j].start;
                if (std::abs(current_end.x - s_start.x) < best_dist &&
                    std::abs(current_end.y - s_start.y) < best_dist &&
                    std::abs(current_end.z - s_start.z) < best_dist) {
                    double d_start = current_end.distance_to(s_start);
                    if (d_start < best_dist) {
                        best_dist = d_start;
                        best_idx = j;
                        reverse_best = false;
                        found_next = true;
                    }
                }

                const Point3D& s_end = segments[j].end;
                if (std::abs(current_end.x - s_end.x) < best_dist &&
                    std::abs(current_end.y - s_end.y) < best_dist &&
                    std::abs(current_end.z - s_end.z) < best_dist) {
                    double d_end = current_end.distance_to(s_end);
                    if (d_end < best_dist) {
                        best_dist = d_end;
                        best_idx = j;
                        reverse_best = true;
                        found_next = true;
                    }
                }
            }

            if (found_next) {
                DispenseSegment next_seg = segments[best_idx];
                if (reverse_best) {
                    // Reverse segment direction
                    std::swap(next_seg.start, next_seg.end);
                    std::reverse(next_seg.samples.begin(), next_seg.samples.end());
                }
                current_end = next_seg.end;
                current_path.segments.push_back(std::move(next_seg));
                visited[best_idx] = true;
            }
        }

        paths.push_back(std::move(current_path));
    }

    GLUE_LOG_INFO("DispenseGeometryExtractor", "Chained into " + std::to_string(paths.size()) + " continuous paths");
    return paths;
}

} // namespace glue

