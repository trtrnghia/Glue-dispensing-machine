#pragma once

#include "shared_types/geometry_types.hpp"
#include "shared_types/projection_view.hpp"
#include <TopoDS_Shape.hxx>
#include <TopoDS_Edge.hxx>
#include <vector>

namespace glue {

struct ProjectionOptions {
    double deflection_mm = 0.05;    // chordal deflection used to sample curves
    double parallel_tol_mm = 0.05;  // max depth variation for a sketch curve to lie in the view plane
    double join_tol_mm = 0.05;      // max endpoint gap when chaining sketch curves into contours
    bool compute_hidden = true;     // hidden body edges (dashed)
    bool compute_facets = false;    // compute 3D surface facets if needed (default false to save CPU/memory)
};

// A free sketch curve (no parent face) sampled once in 3D.
struct SketchCurve3D {
    int id = -1;
    std::vector<Point3D> samples;
};

// A chain of connected sketch curves as seen in one view.
struct SketchContour2D {
    int id = -1;
    std::vector<int> curve_ids;
    Polyline2D points;
    bool closed = false;
    bool selectable = false;  // true only when the contour lies in a plane parallel to the view
    double depth_mm = 0.0;    // mean depth along view normal
    double length_mm = 0.0;
    Point2D bb_min, bb_max;
};

// Body outline (hidden-line removed) + front-facing surface facets for solid shading.
struct BodyProjection {
    std::vector<Polyline2D> visible;
    std::vector<Polyline2D> hidden;
    std::vector<ProjectedFacet> facets;
    double elapsed_ms = 0.0;
};

class ViewProjector {
public:
    // Sample free sketch curves once (3D). Cheap; reused by all six views.
    static std::vector<SketchCurve3D> sample_curves(const std::vector<TopoDS_Edge>& edges,
                                                    const ProjectionOptions& opt = {});

    // Project sampled sketch curves into a view and chain them into contours. Pure math, fast.
    static std::vector<SketchContour2D> project_sketches(const std::vector<SketchCurve3D>& curves,
                                                         StdView view,
                                                         const ProjectionOptions& opt = {});

    // Exact hidden-line projection of the body for one view (thread-safe per call).
    static BodyProjection project_body(const TopoDS_Shape& body, StdView view,
                                       const ProjectionOptions& opt = {});

    // Projected 2D bounds of a 3D axis-aligned box in the given view.
    static void projected_bounds(const Point3D& bmin, const Point3D& bmax, StdView view,
                                 Point2D& out_min, Point2D& out_max);
};

} // namespace glue
