#include "cad_engine/face_picker.hpp"
#include "shared_types/error_types.hpp"
#include "shared_types/logger.hpp"

#include <BRepAdaptor_Surface.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <TopAbs_Orientation.hxx>

namespace glue {

bool FacePicker::is_planar(const TopoDS_Face& face) {
    if (face.IsNull()) return false;
    BRepAdaptor_Surface surf(face, Standard_True);
    return (surf.GetType() == GeomAbs_Plane);
}

WorkingFace FacePicker::extract_working_face(const TopoDS_Face& face, int face_id) {
    if (face.IsNull()) {
        throw InvalidShapeError("Passed face is null");
    }

    BRepAdaptor_Surface surf(face, Standard_True);
    if (surf.GetType() != GeomAbs_Plane) {
        throw NonPlanarFaceError("Face (ID: " + std::to_string(face_id) + ") is not a planar surface (GeomAbs_Plane required)");
    }

    WorkingFace wf;
    wf.face_id = face_id;
    wf.is_planar = true;

    // 1. Calculate center of mass and area
    GProp_GProps gprops;
    BRepGProp::SurfaceProperties(face, gprops);
    gp_Pnt com = gprops.CentreOfMass();
    wf.area = gprops.Mass();
    wf.center = Point3D(com.X(), com.Y(), com.Z());

    // 2. Extract normal vector with orientation check
    gp_Pln pln = surf.Plane();
    gp_Dir dir = pln.Axis().Direction();
    if (face.Orientation() == TopAbs_REVERSED) {
        dir.Reverse();
    }
    wf.normal = Vector3D(dir.X(), dir.Y(), dir.Z()).normalized();

    // 3. Compute deterministic in-plane orthogonal axes
    compute_local_axes(wf.normal, wf.axis_x, wf.axis_y);

    GLUE_LOG_INFO("FacePicker", "Working face " + std::to_string(face_id) + " extracted. Center: (" +
                  std::to_string(wf.center.x) + ", " + std::to_string(wf.center.y) + ", " + std::to_string(wf.center.z) +
                  ") Normal: (" + std::to_string(wf.normal.x) + ", " + std::to_string(wf.normal.y) + ", " + std::to_string(wf.normal.z) +
                  ") Area: " + std::to_string(wf.area) + " mm^2");

    return wf;
}

void FacePicker::compute_local_axes(const Vector3D& normal, Vector3D& out_x, Vector3D& out_y) {
    Vector3D n = normal.normalized();

    // Choose reference axis not parallel to normal
    Vector3D ref(1.0, 0.0, 0.0);
    if (std::abs(n.dot(ref)) > 0.9) {
        ref = Vector3D(0.0, 1.0, 0.0);
    }

    // Gram-Schmidt orthogonalization: X = (ref - (ref . n) * n)
    Vector3D proj = ref - (n * ref.dot(n));
    out_x = proj.normalized();

    // Y = Z x X (Right-handed frame)
    out_y = n.cross(out_x).normalized();
}

} // namespace glue

