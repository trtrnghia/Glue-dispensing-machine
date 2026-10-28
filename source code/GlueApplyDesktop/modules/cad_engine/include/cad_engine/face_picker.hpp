#pragma once

#include "shared_types/working_face.hpp"
#include <TopoDS_Face.hxx>

namespace glue {

class FacePicker {
public:
    FacePicker() = default;

    // Check if the given face is geometrically planar
    static bool is_planar(const TopoDS_Face& face);

    // Extract working face and establish local coordinate system
    // Throws NonPlanarFaceError if face is not planar
    static WorkingFace extract_working_face(const TopoDS_Face& face, int face_id = 0);

private:
    // Computes deterministic in-plane orthogonal axes
    static void compute_local_axes(const Vector3D& normal, Vector3D& out_x, Vector3D& out_y);
};

} // namespace glue

