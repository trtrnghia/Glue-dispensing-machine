#include "cad_engine/step_reader.hpp"
#include "shared_types/error_types.hpp"
#include "shared_types/logger.hpp"

#include <STEPControl_Reader.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <Interface_Static.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <BRep_Builder.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <BRepGProp.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <gp_Ax1.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <filesystem>
#include <cmath>

namespace glue {

bool StepReader::load_file(const std::string& filepath) {
    GLUE_LOG_INFO("StepReader", "Loading STEP file: " + filepath);

    if (!std::filesystem::exists(filepath)) {
        throw StepLoadError("File not found: " + filepath);
    }

    // Keep free (non-manifold) geometry such as 2D/3D sketch curves
    Interface_Static::SetIVal("read.step.nonmanifold", 1);

    STEPControl_Reader reader;
    IFSelect_ReturnStatus status = reader.ReadFile(filepath.c_str());
    if (status != IFSelect_RetDone) {
        throw StepLoadError("Failed to parse STEP file: " + filepath +
                            " (status code: " + std::to_string(static_cast<int>(status)) + ")");
    }
    if (reader.NbRootsForTransfer() <= 0) {
        throw StepLoadError("No transferrable roots found in STEP file: " + filepath);
    }
    if (reader.TransferRoots() <= 0) {
        throw StepLoadError("TransferRoots failed or produced no shapes for: " + filepath);
    }

    shape_ = reader.OneShape();
    if (shape_.IsNull()) {
        throw InvalidShapeError("Resulting shape from STEP file is null: " + filepath);
    }

    original_shape_ = shape_;
    is_transformed_ = false;
    info_ = StepModelInfo();
    info_.filepath = filepath;
    rebuild();

    GLUE_LOG_INFO("StepReader", "STEP loaded. Solids: " + std::to_string(info_.solid_count) +
                  ", Faces: " + std::to_string(info_.face_count) +
                  ", Edges: " + std::to_string(info_.edge_count) +
                  " (sketch curves: " + std::to_string(info_.unbodied_curve_count) +
                  ", body edges: " + std::to_string(info_.body_edge_count) + ")");
    return true;
}

void StepReader::rebuild() {
    extract_entities();
    compute_bounding_box();
    info_.body_center = compute_body_center();
}

void StepReader::extract_entities() {
    solids_.clear();
    faces_.clear();
    edges_.clear();
    unbodied_curves_.clear();
    body_edges_.clear();
    unbodied_map_.Clear();
    body_map_.Clear();

    for (TopExp_Explorer exp(shape_, TopAbs_SOLID); exp.More(); exp.Next()) {
        solids_.push_back(TopoDS::Solid(exp.Current()));
    }

    // Unique faces + a faces-only compound used for hidden-line projection
    TopTools_IndexedMapOfShape face_map;
    TopExp::MapShapes(shape_, TopAbs_FACE, face_map);
    faces_.reserve(face_map.Extent());
    BRep_Builder builder;
    TopoDS_Compound body;
    builder.MakeCompound(body);
    for (Standard_Integer i = 1; i <= face_map.Extent(); ++i) {
        const TopoDS_Face& f = TopoDS::Face(face_map(i));
        faces_.push_back(f);
        builder.Add(body, f);
    }
    body_shape_ = faces_.empty() ? TopoDS_Shape() : TopoDS_Shape(body);

    // Single pass: unique edges classified by whether they bound any face.
    TopTools_IndexedDataMapOfShapeListOfShape edge_face_map;
    TopExp::MapShapesAndAncestors(shape_, TopAbs_EDGE, TopAbs_FACE, edge_face_map);
    const Standard_Integer ne = edge_face_map.Extent();
    edges_.reserve(ne);
    for (Standard_Integer i = 1; i <= ne; ++i) {
        const TopoDS_Edge& e = TopoDS::Edge(edge_face_map.FindKey(i));
        edges_.push_back(e);
        if (edge_face_map.FindFromIndex(i).IsEmpty()) {
            unbodied_curves_.push_back(e);
            unbodied_map_.Add(e);
        } else {
            body_edges_.push_back(e);
            body_map_.Add(e);
        }
    }

    info_.solid_count = solids_.size();
    info_.face_count = faces_.size();
    info_.edge_count = edges_.size();
    info_.unbodied_curve_count = unbodied_curves_.size();
    info_.body_edge_count = body_edges_.size();
}

void StepReader::compute_bounding_box() {
    if (shape_.IsNull()) return;
    Bnd_Box box;
    BRepBndLib::Add(shape_, box);
    if (!box.IsVoid()) {
        Standard_Real xmin, ymin, zmin, xmax, ymax, zmax;
        box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
        info_.bbox_min = Point3D(xmin, ymin, zmin);
        info_.bbox_max = Point3D(xmax, ymax, zmax);
    }
}

Point3D StepReader::compute_body_center() const {
    if (shape_.IsNull()) return Point3D(0.0, 0.0, 0.0);

    GProp_GProps vol_props;
    BRepGProp::VolumeProperties(shape_, vol_props);
    if (vol_props.Mass() > 1e-4) {
        gp_Pnt p = vol_props.CentreOfMass();
        return Point3D(p.X(), p.Y(), p.Z());
    }

    GProp_GProps surf_props;
    BRepGProp::SurfaceProperties(shape_, surf_props);
    if (surf_props.Mass() > 1e-4) {
        gp_Pnt p = surf_props.CentreOfMass();
        return Point3D(p.X(), p.Y(), p.Z());
    }

    return Point3D((info_.bbox_min.x + info_.bbox_max.x) * 0.5,
                   (info_.bbox_min.y + info_.bbox_max.y) * 0.5,
                   (info_.bbox_min.z + info_.bbox_max.z) * 0.5);
}

void StepReader::apply_transform(const gp_Trsf& trsf) {
    BRepBuilderAPI_Transform transformer(shape_, trsf, Standard_True);
    if (!transformer.IsDone()) {
        GLUE_LOG_ERROR("StepReader", "BRepBuilderAPI_Transform failed");
        return;
    }
    shape_ = transformer.Shape();
    is_transformed_ = true;
    rebuild();
}

void StepReader::rotate_around_body_center(const Vector3D& axis, double angle_deg) {
    if (shape_.IsNull() || std::abs(angle_deg) < 1e-5) return;

    const Point3D c = info_.body_center;
    Vector3D ax = axis.normalized();
    if (ax.length() < 1e-6) ax = Vector3D(0.0, 0.0, 1.0);

    gp_Trsf trsf;
    trsf.SetRotation(gp_Ax1(gp_Pnt(c.x, c.y, c.z), gp_Dir(ax.x, ax.y, ax.z)), angle_deg * (PI / 180.0));
    apply_transform(trsf);
}

void StepReader::rotate_around_body_center(double ax_deg, double ay_deg, double az_deg) {
    if (shape_.IsNull()) return;
    if (std::abs(ax_deg) < 1e-5 && std::abs(ay_deg) < 1e-5 && std::abs(az_deg) < 1e-5) return;

    const Point3D c = info_.body_center;
    const gp_Pnt pc(c.x, c.y, c.z);
    gp_Trsf total;
    const double k = PI / 180.0;
    if (std::abs(ax_deg) >= 1e-5) { gp_Trsf r; r.SetRotation(gp_Ax1(pc, gp_Dir(1, 0, 0)), ax_deg * k); total.Multiply(r); }
    if (std::abs(ay_deg) >= 1e-5) { gp_Trsf r; r.SetRotation(gp_Ax1(pc, gp_Dir(0, 1, 0)), ay_deg * k); total.Multiply(r); }
    if (std::abs(az_deg) >= 1e-5) { gp_Trsf r; r.SetRotation(gp_Ax1(pc, gp_Dir(0, 0, 1)), az_deg * k); total.Multiply(r); }
    apply_transform(total);
}

void StepReader::reset_orientation() {
    if (original_shape_.IsNull()) return;
    shape_ = original_shape_;
    is_transformed_ = false;
    rebuild();
}

TopoDS_Face StepReader::get_face(size_t index) const {
    if (index >= faces_.size()) {
        throw InvalidShapeError("Face index " + std::to_string(index) +
                                " out of range (total faces: " + std::to_string(faces_.size()) + ")");
    }
    return faces_[index];
}

} // namespace glue
