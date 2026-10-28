#pragma once

#include "shared_types/working_face.hpp"
#include <TopoDS_Shape.hxx>
#include <TopoDS_Edge.hxx>
#include <vector>
#include <string>

namespace glue {

struct SpatialFilterDiagnostics {
    size_t total_edges_checked = 0;
    size_t accepted_edges_count = 0;
    size_t rejected_above_count = 0;
    size_t rejected_below_count = 0;
    size_t rejected_skewed_count = 0;
    double configured_tolerance_mm = 0.01;

    std::string summary() const {
        return "Total: " + std::to_string(total_edges_checked) +
               " | Accepted on plane: " + std::to_string(accepted_edges_count) +
               " | Rejected (above: " + std::to_string(rejected_above_count) +
               ", below: " + std::to_string(rejected_below_count) +
               ", skewed: " + std::to_string(rejected_skewed_count) +
               ") [Tol: " + std::to_string(configured_tolerance_mm) + " mm]";
    }
};

class SpatialFilter {
public:
    explicit SpatialFilter(double tolerance_mm = 0.01)
        : tolerance_mm_(tolerance_mm) {}

    void set_tolerance_mm(double tol) { tolerance_mm_ = tol; }
    double tolerance_mm() const { return tolerance_mm_; }

    // Filter edges belonging to the working face plane
    std::vector<TopoDS_Edge> filter_edges(const std::vector<TopoDS_Edge>& edges,
                                          const WorkingFace& working_face,
                                          SpatialFilterDiagnostics& out_diag) const;

    // Filter edges directly from a TopoDS_Shape.
    // If only_unbodied is true, only standalone curves/lines (not part of any solid body) are extracted.
    std::vector<TopoDS_Edge> filter_shape(const TopoDS_Shape& shape,
                                          const WorkingFace& working_face,
                                          SpatialFilterDiagnostics& out_diag,
                                          bool only_unbodied = false) const;

private:
    double tolerance_mm_ = 0.01;
};

} // namespace glue

