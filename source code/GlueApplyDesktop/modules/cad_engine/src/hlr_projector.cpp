#include "cad_engine/hlr_projector.hpp"
#include "shared_types/logger.hpp"

#include <HLRBRep_Algo.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <GeomAbs_CurveType.hxx>

namespace glue {

HlrResult HlrProjector::project(const TopoDS_Shape& shape, const WorkingFace& working_face) const {
    HlrResult result;
    if (shape.IsNull()) return result;

    GLUE_LOG_INFO("HlrProjector", "Starting HLR projection for face " + std::to_string(working_face.face_id));

    // Construct projector: Origin at C_face, view along -Z_local, horizontal axis X_local
    gp_Pnt origin(working_face.center.x, working_face.center.y, working_face.center.z);
    gp_Dir view_dir(-working_face.normal.x, -working_face.normal.y, -working_face.normal.z);
    gp_Dir x_dir(working_face.axis_x.x, working_face.axis_x.y, working_face.axis_x.z);

    gp_Ax2 view_axes(origin, view_dir, x_dir);
    HLRAlgo_Projector projector(view_axes);

    Handle(HLRBRep_Algo) hlr = new HLRBRep_Algo();
    hlr->Add(shape);
    hlr->Projector(projector);
    hlr->Update();
    hlr->Hide();

    HLRBRep_HLRToShape hlr_shapes(hlr);

    // 1. Visible sharp edges
    TopoDS_Shape v_compound = hlr_shapes.VCompound();
    result.visible_segments = extract_projected_edges(v_compound, working_face, EdgeVisibility::Visible);

    // 2. OutLine / Silhouette edges
    TopoDS_Shape out_compound = hlr_shapes.OutLineVCompound();
    result.silhouette_segments = extract_projected_edges(out_compound, working_face, EdgeVisibility::Silhouette);

    // 3. Visible smooth / fillet transition edges (Rg1LineVCompound)
    TopoDS_Shape rg1_compound = hlr_shapes.Rg1LineVCompound();
    auto smooth_segs = extract_projected_edges(rg1_compound, working_face, EdgeVisibility::Visible);
    result.visible_segments.insert(result.visible_segments.end(), smooth_segs.begin(), smooth_segs.end());

    // 4. Hidden edges
    TopoDS_Shape h_compound = hlr_shapes.HCompound();
    result.hidden_segments = extract_projected_edges(h_compound, working_face, EdgeVisibility::Hidden);

    GLUE_LOG_INFO("HlrProjector", "HLR complete. Visible: " + std::to_string(result.visible_segments.size()) +
                  ", Silhouette: " + std::to_string(result.silhouette_segments.size()) +
                  ", Hidden: " + std::to_string(result.hidden_segments.size()));

    return result;
}

std::vector<ProjectedSegment> HlrProjector::extract_projected_edges(const TopoDS_Shape& compound_shape,
                                                                    const WorkingFace& /*working_face*/,
                                                                    EdgeVisibility visibility) const {
    std::vector<ProjectedSegment> segments;
    if (compound_shape.IsNull()) return segments;

    for (TopExp_Explorer exp(compound_shape, TopAbs_EDGE); exp.More(); exp.Next()) {
        TopoDS_Edge edge = TopoDS::Edge(exp.Current());
        if (edge.IsNull()) continue;

        try {
            BRepAdaptor_Curve curve(edge);
            ProjectedSegment seg;
            seg.visibility = visibility;

            GeomAbs_CurveType ctype = curve.GetType();
            if (ctype == GeomAbs_Line) {
                seg.type = SegmentType::Line;
                gp_Pnt p1 = curve.Value(curve.FirstParameter());
                gp_Pnt p2 = curve.Value(curve.LastParameter());
                seg.start = Point2D(p1.X(), p1.Y());
                seg.end = Point2D(p2.X(), p2.Y());
                seg.samples = {seg.start, seg.end};
            } else {
                seg.type = (ctype == GeomAbs_Circle) ? SegmentType::Circle : SegmentType::BSplineSampled;
                GCPnts_QuasiUniformDeflection defl(curve, 0.05); // 50 micron deflection
                if (defl.IsDone() && defl.NbPoints() >= 2) {
                    seg.samples.reserve(defl.NbPoints());
                    for (int i = 1; i <= defl.NbPoints(); ++i) {
                        gp_Pnt p = defl.Value(i);
                        seg.samples.push_back(Point2D(p.X(), p.Y()));
                    }
                } else {
                    const int samples = 20;
                    double u1 = curve.FirstParameter();
                    double u2 = curve.LastParameter();
                    seg.samples.reserve(samples);
                    for (int i = 0; i < samples; ++i) {
                        double t = static_cast<double>(i) / (samples - 1);
                        gp_Pnt p = curve.Value(u1 + t * (u2 - u1));
                        seg.samples.emplace_back(p.X(), p.Y());
                    }
                }
                if (!seg.samples.empty()) {
                    seg.start = seg.samples.front();
                    seg.end = seg.samples.back();
                }
            }

            if (seg.length_mm() > 1e-4) {
                segments.push_back(std::move(seg));
            }
        } catch (...) {
            // Skip problematic edge
        }
    }

    return segments;
}

} // namespace glue

