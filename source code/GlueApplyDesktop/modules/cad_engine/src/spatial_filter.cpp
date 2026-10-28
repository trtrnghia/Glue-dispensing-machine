#include "cad_engine/spatial_filter.hpp"
#include "shared_types/logger.hpp"

#include <BRepAdaptor_Curve.hxx>
#include <GeomAbs_CurveType.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS.hxx>
#include <gp_Pnt.hxx>
#include <cmath>

namespace glue {

std::vector<TopoDS_Edge> SpatialFilter::filter_edges(const std::vector<TopoDS_Edge>& edges,
                                                     const WorkingFace& working_face,
                                                     SpatialFilterDiagnostics& out_diag) const {
    out_diag = SpatialFilterDiagnostics();
    out_diag.configured_tolerance_mm = tolerance_mm_;
    out_diag.total_edges_checked = edges.size();

    std::vector<TopoDS_Edge> accepted;
    accepted.reserve(edges.size());

    for (const auto& edge : edges) {
        if (edge.IsNull()) continue;

        try {
            BRepAdaptor_Curve curve(edge);
            Standard_Real u1 = curve.FirstParameter();
            Standard_Real u2 = curve.LastParameter();

            // Fast path for straight lines (common case in CAD models)
            if (curve.GetType() == GeomAbs_Line) {
                gp_Pnt p1 = curve.Value(u1);
                gp_Pnt p2 = curve.Value(u2);
                double d1 = working_face.distance_to_plane(Point3D(p1.X(), p1.Y(), p1.Z()));
                double d2 = working_face.distance_to_plane(Point3D(p2.X(), p2.Y(), p2.Z()));

                if (std::abs(d1) <= tolerance_mm_ && std::abs(d2) <= tolerance_mm_) {
                    accepted.push_back(edge);
                    out_diag.accepted_edges_count++;
                } else {
                    double min_d = std::min(d1, d2);
                    double max_d = std::max(d1, d2);
                    if (min_d > tolerance_mm_) {
                        out_diag.rejected_above_count++;
                    } else if (max_d < -tolerance_mm_) {
                        out_diag.rejected_below_count++;
                    } else {
                        out_diag.rejected_skewed_count++;
                    }
                }
                continue;
            }

            // Sample 5 points along curved geometries: 0%, 25%, 50%, 75%, 100%
            const int num_samples = 5;
            bool on_plane = true;
            double min_d = 1e9;
            double max_d = -1e9;

            for (int i = 0; i < num_samples; ++i) {
                double t = static_cast<double>(i) / (num_samples - 1);
                double u = u1 + t * (u2 - u1);
                gp_Pnt p = curve.Value(u);

                Point3D pt(p.X(), p.Y(), p.Z());
                double dist = working_face.distance_to_plane(pt);

                if (dist < min_d) min_d = dist;
                if (dist > max_d) max_d = dist;

                if (std::abs(dist) > tolerance_mm_) {
                    on_plane = false;
                }
            }

            if (on_plane) {
                accepted.push_back(edge);
                out_diag.accepted_edges_count++;
            } else {
                if (min_d > tolerance_mm_) {
                    out_diag.rejected_above_count++;
                } else if (max_d < -tolerance_mm_) {
                    out_diag.rejected_below_count++;
                } else {
                    out_diag.rejected_skewed_count++;
                }
            }
        } catch (...) {
            // Degenerate or non-evaluable edge
            out_diag.rejected_skewed_count++;
        }
    }

    GLUE_LOG_INFO("SpatialFilter", out_diag.summary());
    return accepted;
}

std::vector<TopoDS_Edge> SpatialFilter::filter_shape(const TopoDS_Shape& shape,
                                                     const WorkingFace& working_face,
                                                     SpatialFilterDiagnostics& out_diag,
                                                     bool only_unbodied) const {
    std::vector<TopoDS_Edge> edges;
    if (only_unbodied) {
        TopTools_IndexedDataMapOfShapeListOfShape edge_face_map;
        TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, edge_face_map);
        for (Standard_Integer i = 1; i <= edge_face_map.Extent(); ++i) {
            const TopTools_ListOfShape& face_list = edge_face_map.FindFromIndex(i);
            if (face_list.IsEmpty()) {
                edges.push_back(TopoDS::Edge(edge_face_map.FindKey(i)));
            }
        }
    } else {
        for (TopExp_Explorer exp(shape, TopAbs_EDGE); exp.More(); exp.Next()) {
            edges.push_back(TopoDS::Edge(exp.Current()));
        }
    }
    return filter_edges(edges, working_face, out_diag);
}

} // namespace glue

