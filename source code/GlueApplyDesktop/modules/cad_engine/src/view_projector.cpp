#include "cad_engine/view_projector.hpp"
#include "shared_types/logger.hpp"

#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <GeomAbs_CurveType.hxx>
#include <HLRBRep_Algo.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <Poly_Triangulation.hxx>
#include <Poly_Triangle.hxx>
#include <chrono>
#include <cmath>
#include <algorithm>

namespace glue {

std::vector<SketchCurve3D> ViewProjector::sample_curves(const std::vector<TopoDS_Edge>& edges,
                                                        const ProjectionOptions& opt) {
    std::vector<SketchCurve3D> result;
    result.reserve(edges.size());
    int id_counter = 0;

    for (const auto& edge : edges) {
        if (edge.IsNull()) continue;
        try {
            BRepAdaptor_Curve curve(edge);
            SketchCurve3D sc;
            sc.id = id_counter++;

            GeomAbs_CurveType ctype = curve.GetType();
            if (ctype == GeomAbs_Line) {
                gp_Pnt p1 = curve.Value(curve.FirstParameter());
                gp_Pnt p2 = curve.Value(curve.LastParameter());
                sc.samples = {
                    Point3D(p1.X(), p1.Y(), p1.Z()),
                    Point3D(p2.X(), p2.Y(), p2.Z())
                };
            } else {
                GCPnts_QuasiUniformDeflection defl(curve, opt.deflection_mm);
                if (defl.IsDone() && defl.NbPoints() >= 2) {
                    sc.samples.reserve(defl.NbPoints());
                    for (int i = 1; i <= defl.NbPoints(); ++i) {
                        gp_Pnt p = defl.Value(i);
                        sc.samples.emplace_back(p.X(), p.Y(), p.Z());
                    }
                } else {
                    const int n_pts = 24;
                    double u1 = curve.FirstParameter();
                    double u2 = curve.LastParameter();
                    sc.samples.reserve(n_pts);
                    for (int i = 0; i < n_pts; ++i) {
                        double t = static_cast<double>(i) / (n_pts - 1);
                        gp_Pnt p = curve.Value(u1 + t * (u2 - u1));
                        sc.samples.emplace_back(p.X(), p.Y(), p.Z());
                    }
                }
            }

            if (sc.samples.size() >= 2) {
                result.push_back(std::move(sc));
            }
        } catch (...) {
            // Ignore degenerate edge
        }
    }
    return result;
}

std::vector<SketchContour2D> ViewProjector::project_sketches(const std::vector<SketchCurve3D>& curves,
                                                             StdView view,
                                                             const ProjectionOptions& opt) {
    struct ProjectedCurve {
        int orig_id = -1;
        Polyline2D pts;
        bool is_flat = false;
        double mean_depth = 0.0;
        double length = 0.0;
    };

    const WorkingFace frame = std_view_frame(view);
    std::vector<ProjectedCurve> flat_curves;
    std::vector<ProjectedCurve> skew_curves;

    for (const auto& sc : curves) {
        if (sc.samples.size() < 2) continue;

        ProjectedCurve pc;
        pc.orig_id = sc.id;
        pc.pts.reserve(sc.samples.size());

        double min_d = 1e12, max_d = -1e12, sum_d = 0.0;
        double seg_len = 0.0;

        for (size_t i = 0; i < sc.samples.size(); ++i) {
            const auto& pt3 = sc.samples[i];
            double u = frame.axis_x.dot(Vector3D(pt3.x, pt3.y, pt3.z));
            double v = frame.axis_y.dot(Vector3D(pt3.x, pt3.y, pt3.z));
            double d = frame.normal.dot(Vector3D(pt3.x, pt3.y, pt3.z));

            pc.pts.emplace_back(u, v);
            min_d = std::min(min_d, d);
            max_d = std::max(max_d, d);
            sum_d += d;

            if (i > 0) {
                seg_len += pc.pts[i - 1].distance_to(pc.pts[i]);
            }
        }

        pc.mean_depth = sum_d / static_cast<double>(sc.samples.size());
        pc.length = seg_len;
        pc.is_flat = ((max_d - min_d) <= opt.parallel_tol_mm);

        if (pc.is_flat) {
            flat_curves.push_back(std::move(pc));
        } else {
            skew_curves.push_back(std::move(pc));
        }
    }

    std::vector<SketchContour2D> contours;
    int contour_id = 0;

    // Chain flat curves into selectable contours (connecting curves at similar depth)
    std::vector<bool> used_flat(flat_curves.size(), false);
    for (size_t i = 0; i < flat_curves.size(); ++i) {
        if (used_flat[i]) continue;

        SketchContour2D c;
        c.id = contour_id++;
        c.selectable = true;
        c.curve_ids.push_back(flat_curves[i].orig_id);
        c.points = flat_curves[i].pts;
        c.depth_mm = flat_curves[i].mean_depth;
        c.length_mm = flat_curves[i].length;
        used_flat[i] = true;

        bool extended = true;
        while (extended) {
            extended = false;
            Point2D tail = c.points.back();
            Point2D head = c.points.front();

            // Check if loop already closed
            if (c.points.size() > 2 && head.distance_to(tail) <= opt.join_tol_mm) {
                c.closed = true;
                break;
            }

            double best_gap = opt.join_tol_mm;
            size_t best_j = flat_curves.size();
            bool append_forward = true;

            for (size_t j = 0; j < flat_curves.size(); ++j) {
                if (used_flat[j]) continue;
                if (std::abs(flat_curves[j].mean_depth - c.depth_mm) > opt.parallel_tol_mm * 2.0) continue;

                const auto& cand = flat_curves[j];
                double d_tf = tail.distance_to(cand.pts.front());
                double d_tb = tail.distance_to(cand.pts.back());

                if (d_tf < best_gap) {
                    best_gap = d_tf;
                    best_j = j;
                    append_forward = true;
                }
                if (d_tb < best_gap) {
                    best_gap = d_tb;
                    best_j = j;
                    append_forward = false;
                }
            }

            if (best_j < flat_curves.size()) {
                used_flat[best_j] = true;
                const auto& cand = flat_curves[best_j];
                c.curve_ids.push_back(cand.orig_id);
                c.length_mm += cand.length;

                if (append_forward) {
                    c.points.insert(c.points.end(), cand.pts.begin() + 1, cand.pts.end());
                } else {
                    for (int k = static_cast<int>(cand.pts.size()) - 2; k >= 0; --k) {
                        c.points.push_back(cand.pts[k]);
                    }
                }
                extended = true;
            }
        }

        if (c.points.size() >= 3 && c.points.front().distance_to(c.points.back()) <= opt.join_tol_mm) {
            c.closed = true;
            c.points.back() = c.points.front();
        }

        // Compute 2D bounding box
        c.bb_min = c.points.front();
        c.bb_max = c.points.front();
        for (const auto& p : c.points) {
            c.bb_min.x = std::min(c.bb_min.x, p.x);
            c.bb_min.y = std::min(c.bb_min.y, p.y);
            c.bb_max.x = std::max(c.bb_max.x, p.x);
            c.bb_max.y = std::max(c.bb_max.y, p.y);
        }
        contours.push_back(std::move(c));
    }

    // Skew curves (not parallel to this view plane) -> marked selectable = false
    for (const auto& sc : skew_curves) {
        SketchContour2D c;
        c.id = contour_id++;
        c.selectable = false;
        c.curve_ids = {sc.orig_id};
        c.points = sc.pts;
        c.depth_mm = sc.mean_depth;
        c.length_mm = sc.length;
        c.closed = false;
        c.bb_min = c.points.front();
        c.bb_max = c.points.front();
        for (const auto& p : c.points) {
            c.bb_min.x = std::min(c.bb_min.x, p.x);
            c.bb_min.y = std::min(c.bb_min.y, p.y);
            c.bb_max.x = std::max(c.bb_max.x, p.x);
            c.bb_max.y = std::max(c.bb_max.y, p.y);
        }
        contours.push_back(std::move(c));
    }

    return contours;
}

static void extract_edges_to_polylines(const TopoDS_Shape& shape,
                                      double deflection_mm,
                                      std::vector<Polyline2D>& out) {
    if (shape.IsNull()) return;
    for (TopExp_Explorer exp(shape, TopAbs_EDGE); exp.More(); exp.Next()) {
        TopoDS_Edge edge = TopoDS::Edge(exp.Current());
        if (edge.IsNull()) continue;
        try {
            BRepAdaptor_Curve curve(edge);
            GeomAbs_CurveType ctype = curve.GetType();
            Polyline2D poly;

            if (ctype == GeomAbs_Line) {
                gp_Pnt p1 = curve.Value(curve.FirstParameter());
                gp_Pnt p2 = curve.Value(curve.LastParameter());
                poly.emplace_back(p1.X(), p1.Y());
                poly.emplace_back(p2.X(), p2.Y());
            } else {
                GCPnts_QuasiUniformDeflection defl(curve, deflection_mm);
                if (defl.IsDone() && defl.NbPoints() >= 2) {
                    poly.reserve(defl.NbPoints());
                    for (int i = 1; i <= defl.NbPoints(); ++i) {
                        gp_Pnt p = defl.Value(i);
                        poly.emplace_back(p.X(), p.Y());
                    }
                } else {
                    const int samples = 20;
                    double u1 = curve.FirstParameter();
                    double u2 = curve.LastParameter();
                    poly.reserve(samples);
                    for (int i = 0; i < samples; ++i) {
                        double t = static_cast<double>(i) / (samples - 1);
                        gp_Pnt p = curve.Value(u1 + t * (u2 - u1));
                        poly.emplace_back(p.X(), p.Y());
                    }
                }
            }

            // Calculate cumulative arc length of the polyline.
            // Do NOT filter by poly.front().distance_to(poly.back()), as closed circular loops
            // have front == back (distance 0.0) but non-zero length!
            double total_len = 0.0;
            for (size_t i = 1; i < poly.size(); ++i) {
                total_len += poly[i - 1].distance_to(poly[i]);
            }

            if (poly.size() >= 2 && total_len > 0.05) {
                out.push_back(std::move(poly));
            }
        } catch (...) {
            // Ignore edge extraction error
        }
    }
}

BodyProjection ViewProjector::project_body(const TopoDS_Shape& body,
                                          StdView view,
                                          const ProjectionOptions& opt) {
    BodyProjection proj;
    if (body.IsNull()) return proj;

    auto t0 = std::chrono::steady_clock::now();

    WorkingFace frame = std_view_frame(view);
    gp_Pnt origin(0.0, 0.0, 0.0);
    gp_Dir view_dir(frame.normal.x, frame.normal.y, frame.normal.z);
    gp_Dir x_dir(frame.axis_x.x, frame.axis_x.y, frame.axis_x.z);
    gp_Ax2 view_axes(origin, view_dir, x_dir);

    HLRAlgo_Projector projector(view_axes);
    Handle(HLRBRep_Algo) hlr = new HLRBRep_Algo();
    hlr->Add(body);
    hlr->Projector(projector);
    hlr->Update();
    hlr->Hide();

    HLRBRep_HLRToShape hlr_shapes(hlr);

    // 1. Visible sharp edges (VCompound) - inner lips, sharp steps, holes, recesses
    extract_edges_to_polylines(hlr_shapes.VCompound(), opt.deflection_mm, proj.visible);

    // 2. Visible silhouette outline (OutLineVCompound) - outer and inner boundary contours
    extract_edges_to_polylines(hlr_shapes.OutLineVCompound(), opt.deflection_mm, proj.visible);

    // 3. Visible smooth / fillet transition edges (G1 - Rg1LineVCompound)
    // Critical for turned parts, cups, lids with bottom chamfers and rounded lips
    extract_edges_to_polylines(hlr_shapes.Rg1LineVCompound(), opt.deflection_mm, proj.visible);

    // Note: Do NOT extract RgNLineVCompound (CN sewn/seam edges of periodic surfaces like
    // cylinders, cones, and surfaces of revolution). They are topological artifacts of B-Rep
    // parametric domain [0, 2pi] and have no physical existence on the workpiece.


    if (opt.compute_hidden) {
        extract_edges_to_polylines(hlr_shapes.HCompound(), opt.deflection_mm, proj.hidden);
        extract_edges_to_polylines(hlr_shapes.OutLineHCompound(), opt.deflection_mm, proj.hidden);
        extract_edges_to_polylines(hlr_shapes.Rg1LineHCompound(), opt.deflection_mm, proj.hidden);
    }

    // 4. Extract front-facing 3D surface facets directly from STEP geometry if requested
    if (opt.compute_facets) {
        try {
            BRepMesh_IncrementalMesh mesher(body, std::max(0.05, opt.deflection_mm * 2.0), Standard_False, 0.5);
            for (TopExp_Explorer exp(body, TopAbs_FACE); exp.More(); exp.Next()) {
                const TopoDS_Face& f = TopoDS::Face(exp.Current());
                TopLoc_Location loc;
                Handle(Poly_Triangulation) tri = BRep_Tool::Triangulation(f, loc);
                if (tri.IsNull()) continue;

                Standard_Integer nbTriangles = tri->NbTriangles();
                for (Standard_Integer t = 1; t <= nbTriangles; ++t) {
                    Standard_Integer n1, n2, n3;
                    tri->Triangle(t).Get(n1, n2, n3);

                    gp_Pnt p1 = tri->Node(n1).Transformed(loc);
                    gp_Pnt p2 = tri->Node(n2).Transformed(loc);
                    gp_Pnt p3 = tri->Node(n3).Transformed(loc);

                    gp_Vec v12(p1, p2);
                    gp_Vec v13(p1, p3);
                    gp_Vec norm = v12 ^ v13;
                    double sq_mag = norm.SquareMagnitude();
                    if (sq_mag < 1e-12) continue;
                    norm.Normalize();
                    if (f.Orientation() == TopAbs_REVERSED) norm.Reverse();

                    double cos_th = norm.X() * frame.normal.x + norm.Y() * frame.normal.y + norm.Z() * frame.normal.z;
                    if (cos_th <= 0.001) continue; // Back-face culling

                    ProjectedFacet facet;
                    facet.cos_theta = std::clamp(cos_th, 0.0, 1.0);
                    facet.p1 = Point2D(frame.axis_x.dot(Vector3D(p1.X(), p1.Y(), p1.Z())),
                                       frame.axis_y.dot(Vector3D(p1.X(), p1.Y(), p1.Z())));
                    facet.p2 = Point2D(frame.axis_x.dot(Vector3D(p2.X(), p2.Y(), p2.Z())),
                                       frame.axis_y.dot(Vector3D(p2.X(), p2.Y(), p2.Z())));
                    facet.p3 = Point2D(frame.axis_x.dot(Vector3D(p3.X(), p3.Y(), p3.Z())),
                                       frame.axis_y.dot(Vector3D(p3.X(), p3.Y(), p3.Z())));

                    double d1 = frame.normal.dot(Vector3D(p1.X(), p1.Y(), p1.Z()));
                    double d2 = frame.normal.dot(Vector3D(p2.X(), p2.Y(), p2.Z()));
                    double d3 = frame.normal.dot(Vector3D(p3.X(), p3.Y(), p3.Z()));
                    facet.depth = (d1 + d2 + d3) / 3.0;

                    proj.facets.push_back(facet);
                }
            }
        } catch (...) {}
    }

    auto t1 = std::chrono::steady_clock::now();
    proj.elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

    GLUE_LOG_INFO("ViewProjector", std::string("HLR ") + std_view_key(view) + ": " +
                  std::to_string(proj.visible.size()) + " vis, " +
                  std::to_string(proj.hidden.size()) + " hid in " +
                  std::to_string(proj.elapsed_ms) + " ms");
    return proj;
}

void ViewProjector::projected_bounds(const Point3D& bmin, const Point3D& bmax,
                                    StdView view,
                                    Point2D& out_min, Point2D& out_max) {
    WorkingFace frame = std_view_frame(view);
    Point3D corners[8] = {
        {bmin.x, bmin.y, bmin.z}, {bmax.x, bmin.y, bmin.z},
        {bmin.x, bmax.y, bmin.z}, {bmax.x, bmax.y, bmin.z},
        {bmin.x, bmin.y, bmax.z}, {bmax.x, bmin.y, bmax.z},
        {bmin.x, bmax.y, bmax.z}, {bmax.x, bmax.y, bmax.z}
    };

    out_min = Point2D(1e12, 1e12);
    out_max = Point2D(-1e12, -1e12);

    for (const auto& c : corners) {
        double u = frame.axis_x.dot(Vector3D(c.x, c.y, c.z));
        double v = frame.axis_y.dot(Vector3D(c.x, c.y, c.z));
        out_min.x = std::min(out_min.x, u);
        out_min.y = std::min(out_min.y, v);
        out_max.x = std::max(out_max.x, u);
        out_max.y = std::max(out_max.y, v);
    }
}

} // namespace glue
