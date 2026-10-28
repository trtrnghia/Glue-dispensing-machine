#pragma once

#include "shared_types/geometry_types.hpp"
#include <string>
#include <vector>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Edge.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <gp_Trsf.hxx>

namespace glue {

struct StepModelInfo {
    std::string filepath;
    size_t solid_count = 0;
    size_t face_count = 0;
    size_t edge_count = 0;            // unique edges
    size_t unbodied_curve_count = 0;  // free curves of 2D/3D sketches (no parent face)
    size_t body_edge_count = 0;       // edges bounding faces of a body
    Point3D bbox_min;
    Point3D bbox_max;
    Point3D body_center;
};

class StepReader {
public:
    // Load STEP AP203/AP214/AP242 file. Throws StepLoadError on failure.
    bool load_file(const std::string& filepath);

    const TopoDS_Shape& shape() const { return shape_; }
    // Faces only (solids / shells / faces), without free sketch curves. Use this for HLR.
    const TopoDS_Shape& body_shape() const { return body_shape_; }

    const std::vector<TopoDS_Solid>& solids() const { return solids_; }
    const std::vector<TopoDS_Face>& faces() const { return faces_; }
    const std::vector<TopoDS_Edge>& edges() const { return edges_; }
    const std::vector<TopoDS_Edge>& unbodied_curves() const { return unbodied_curves_; }
    const std::vector<TopoDS_Edge>& body_edges() const { return body_edges_; }

    // O(1) classification. Body edges can never be used as glue paths.
    bool is_body_edge(const TopoDS_Edge& edge) const { return !edge.IsNull() && body_map_.Contains(edge); }
    bool is_unbodied_curve(const TopoDS_Edge& edge) const { return !edge.IsNull() && unbodied_map_.Contains(edge); }

    const StepModelInfo& info() const { return info_; }
    const Point3D& body_center() const { return info_.body_center; }
    bool is_transformed() const { return is_transformed_; }

    TopoDS_Face get_face(size_t index) const;
    Point3D compute_body_center() const;

    void rotate_around_body_center(const Vector3D& axis, double angle_deg);
    void rotate_around_body_center(double angle_x_deg, double angle_y_deg, double angle_z_deg);
    void reset_orientation();

private:
    TopoDS_Shape shape_;
    TopoDS_Shape original_shape_;
    TopoDS_Shape body_shape_;
    bool is_transformed_ = false;

    std::vector<TopoDS_Solid> solids_;
    std::vector<TopoDS_Face> faces_;
    std::vector<TopoDS_Edge> edges_;
    std::vector<TopoDS_Edge> unbodied_curves_;
    std::vector<TopoDS_Edge> body_edges_;
    TopTools_IndexedMapOfShape unbodied_map_;
    TopTools_IndexedMapOfShape body_map_;
    StepModelInfo info_;

    void rebuild();  // extract entities + bbox + center
    void extract_entities();
    void compute_bounding_box();
    void apply_transform(const gp_Trsf& trsf);
};

} // namespace glue
