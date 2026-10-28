#include "cad_viewer.hpp"
#include <Aspect_DisplayConnection.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <WNT_Window.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <Geom_Axis2Placement.hxx>
#include <Quantity_Color.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Compound.hxx>
#include <BRep_Builder.hxx>
#include <AIS_ListOfInteractive.hxx>
#include <Aspect_TypeOfTriedronPosition.hxx>
#include <Aspect_GradientFillMethod.hxx>
#include <V3d_TypeOfOrientation.hxx>
#include <V3d_TypeOfVisualization.hxx>
#include <Prs3d_LineAspect.hxx>
#include <Aspect_TypeOfLine.hxx>
#include <Prs3d_Drawer.hxx>
#include <GeomAbs_Shape.hxx>
#include <Graphic3d_NameOfMaterial.hxx>
#include <Graphic3d_Camera.hxx>
#include <Image_PixMap.hxx>
#include <V3d_ImageDumpOptions.hxx>
#include <Aspect_GradientBackground.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <opencv2/imgproc.hpp>

#include <QMenu>
#include <QCursor>
#include <QApplication>
#include <cmath>

#include "cad_engine/view_projector.hpp"
#include "shared_types/logger.hpp"

namespace glue {

CadViewer::CadViewer(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_NativeWindow);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

CadViewer::~CadViewer() {
    try {
        if (!context_.IsNull()) {
            context_->RemoveAll(Standard_False);
        }
        if (!view_.IsNull()) {
            view_->Remove();
        }
    } catch (...) {}
}

void CadViewer::setViewIndex(int index) {
    if (index >= 0 && index < 6) {
        set_standard_projection(static_cast<StdView>(index));
    } else if (index == 6) {
        home_view();
    }
}

void CadViewer::init_occt() {
    if (!viewer_.IsNull()) return;
    if (width() <= 1 || height() <= 1) return;

    try {
        Handle(Aspect_DisplayConnection) disp = new Aspect_DisplayConnection();
        Handle(OpenGl_GraphicDriver) driver = new OpenGl_GraphicDriver(disp);

        viewer_ = new V3d_Viewer(driver);
        viewer_->SetDefaultLights();
        viewer_->SetLightOn();

        view_ = viewer_->CreateView();
        Handle(WNT_Window) win = new WNT_Window((Aspect_Handle)winId());
        view_->SetWindow(win);
        if (!win->IsMapped()) {
            win->Map();
        }

        // Modern Autodesk Inventor Canvas Gradient (Deep slate to obsidian)
        Quantity_Color col_top(0.12, 0.16, 0.22, Quantity_TOC_RGB);
        Quantity_Color col_bot(0.04, 0.06, 0.09, Quantity_TOC_RGB);
        view_->SetBgGradientColors(col_top, col_bot, Aspect_GradientFillMethod_Vertical, Standard_False);

        // Autodesk Inventor UCS Triad in bottom-left
        view_->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_WHITE, 0.08, V3d_ZBUFFER);

        view_->MustBeResized();

        context_ = new AIS_InteractiveContext(viewer_);
        context_->SetDisplayMode(AIS_Shaded, Standard_True);

        // Shaded with edges configuration
        context_->DefaultDrawer()->SetFaceBoundaryDraw(Standard_True);
        context_->DefaultDrawer()->SetupOwnFaceBoundaryAspect();
        context_->DefaultDrawer()->FaceBoundaryAspect()->SetColor(Quantity_NOC_BLACK);
        context_->DefaultDrawer()->FaceBoundaryAspect()->SetWidth(1.2);
        // Suppress periodic surface seam edges (CN continuity) to match Autodesk Inventor
        context_->DefaultDrawer()->SetFaceBoundaryUpperContinuity(GeomAbs_G1);
    } catch (const Standard_Failure& e) {
        GLUE_LOG_ERROR("CadViewer", std::string("OCCT init failed: ") + e.GetMessageString());
    } catch (const std::exception& e) {
        GLUE_LOG_ERROR("CadViewer", std::string("OCCT init exception: ") + e.what());
    }
}

void CadViewer::paintEvent(QPaintEvent* /*event*/) {
    if (viewer_.IsNull()) {
        init_occt();
    }
    if (!view_.IsNull()) {
        view_->Redraw();
    }
}

void CadViewer::resizeEvent(QResizeEvent* /*event*/) {
    if (width() <= 1 || height() <= 1) return;
    if (viewer_.IsNull()) {
        init_occt();
    }
    if (!view_.IsNull()) {
        view_->MustBeResized();
    }
}

void CadViewer::display_shape(const TopoDS_Shape& body_shape, const std::vector<TopoDS_Edge>& unbodied_curves, bool auto_fit) {
    if (viewer_.IsNull()) init_occt();
    if (context_.IsNull()) return;

    try {
        // Clear previous shapes
        if (!ais_body_shape_.IsNull()) {
            context_->Remove(ais_body_shape_, Standard_False);
            ais_body_shape_.Nullify();
        }
        for (auto& c : ais_unbodied_curves_) {
            if (!c.IsNull()) context_->Remove(c, Standard_False);
        }
        ais_unbodied_curves_.clear();
        shape_to_curve_idx_.clear();
        selected_curve_indices_.clear();
        unbodied_curves_ = unbodied_curves;

        // 1. Shaded Solid Body (Autodesk Inventor Metallic Silver / Light Gray)
        if (!body_shape.IsNull()) {
            ais_body_shape_ = new AIS_Shape(body_shape);
            ais_body_shape_->SetColor(Quantity_Color(0.82, 0.84, 0.86, Quantity_TOC_RGB));
            ais_body_shape_->SetMaterial(Graphic3d_NOM_PLASTIC);
            ais_body_shape_->SetDisplayMode(AIS_Shaded);
            ais_body_shape_->Attributes()->SetFaceBoundaryDraw(Standard_True);
            ais_body_shape_->Attributes()->SetupOwnFaceBoundaryAspect();
            ais_body_shape_->Attributes()->FaceBoundaryAspect()->SetColor(Quantity_NOC_BLACK);
            ais_body_shape_->Attributes()->FaceBoundaryAspect()->SetWidth(1.2);
            // Suppress periodic surface seam edges (CN continuity) to match Autodesk Inventor
            ais_body_shape_->Attributes()->SetFaceBoundaryUpperContinuity(GeomAbs_G1);
            ais_body_shape_->SetPolygonOffsets(Aspect_POM_Fill, 1.0, 1.0);

            context_->Display(ais_body_shape_, Standard_False);
            context_->Activate(ais_body_shape_, 4, Standard_True); // activate face picking for identification
        }

        // 2. Standalone 2D/3D Sketch Curves (Unbodied Curves)
        // Render each curve as an interactive object so the user can click to select/unselect as path
        for (size_t i = 0; i < unbodied_curves_.size(); ++i) {
            const auto& edge = unbodied_curves_[i];
            if (edge.IsNull()) continue;

            Handle(AIS_Shape) ais_c = new AIS_Shape(edge);
            ais_c->SetDisplayMode(AIS_WireFrame);
            // Default unselected color: Cyan
            ais_c->SetColor(Quantity_NOC_CYAN);
            ais_c->SetWidth(2.5);

            context_->Display(ais_c, Standard_False);
            context_->Activate(ais_c, 2, Standard_True); // Edge selection mode

            ais_unbodied_curves_.push_back(ais_c);
            shape_to_curve_idx_[ais_c] = static_cast<int>(i);

            // Auto-select all sketch curves by default
            selected_curve_indices_.insert(static_cast<int>(i));
        }

        update_curve_visuals();

        // 3. Set standard view to Top view (orthographic projection looking straight down)
        set_standard_projection(StdView::Top, auto_fit);

    } catch (const Standard_Failure& e) {
        GLUE_LOG_ERROR("CadViewer", std::string("display_shape failed: ") + e.GetMessageString());
    } catch (const std::exception& e) {
        GLUE_LOG_ERROR("CadViewer", std::string("display_shape exception: ") + e.what());
    }
}

void CadViewer::update_curve_visuals() {
    if (context_.IsNull()) return;

    for (size_t i = 0; i < ais_unbodied_curves_.size(); ++i) {
        auto& ais_c = ais_unbodied_curves_[i];
        if (ais_c.IsNull()) continue;

        bool is_sel = selected_curve_indices_.contains(static_cast<int>(i));
        if (is_sel) {
            // Selected dispensing path: Bright Lime Green, width 4.0 (Exactly like Inventor in user screenshot!)
            context_->SetColor(ais_c, Quantity_NOC_GREEN, Standard_False);
            context_->SetWidth(ais_c, 4.0, Standard_False);
        } else {
            // Unselected: Bright Cyan, width 2.5
            context_->SetColor(ais_c, Quantity_NOC_CYAN, Standard_False);
            context_->SetWidth(ais_c, 2.5, Standard_False);
        }
    }

    if (!view_.IsNull()) view_->Redraw();
}

void CadViewer::set_standard_projection(StdView view, bool auto_fit) {
    current_view_ = view;
    is_isometric_ = false;

    if (view_.IsNull()) return;

    try {
        // Orthographic projection eliminates perspective distortion for true technical views
        if (!view_->Camera().IsNull()) {
            view_->Camera()->SetProjectionType(Graphic3d_Camera::Projection_Orthographic);
        }

        switch (view) {
            case StdView::Top:
                view_->SetProj(V3d_Zpos);
                view_->SetUp(0, 1, 0);
                break;
            case StdView::Bottom:
                view_->SetProj(V3d_Zneg);
                view_->SetUp(0, 1, 0);
                break;
            case StdView::Front:
                view_->SetProj(V3d_Yneg);
                view_->SetUp(0, 0, 1);
                break;
            case StdView::Back:
                view_->SetProj(V3d_Ypos);
                view_->SetUp(0, 0, 1);
                break;
            case StdView::Left:
                view_->SetProj(V3d_Xneg);
                view_->SetUp(0, 0, 1);
                break;
            case StdView::Right:
                view_->SetProj(V3d_Xpos);
                view_->SetUp(0, 0, 1);
                break;
        }

        if (body_center_.x != 0.0 || body_center_.y != 0.0 || body_center_.z != 0.0) {
            view_->SetAt(body_center_.x, body_center_.y, body_center_.z);
        }

        if (auto_fit) {
            view_->FitAll(0.08, Standard_False);
            view_->ZFitAll();
        }
        view_->Redraw();

        emit projectionChanged(view, std_view_frame(view));
        emit_paths_update();

        emit statusMessage(QString("Mặt chiếu: %1 (%2) — Chiếu trực giao đầy đủ khối 3D")
            .arg(QString::fromUtf8(std_view_name_vi(view)))
            .arg(std_view_name_en(view)));

    } catch (const Standard_Failure& e) {
        GLUE_LOG_ERROR("CadViewer", std::string("Projection switch failed: ") + e.GetMessageString());
    }
}

void CadViewer::home_view() {
    is_isometric_ = true;

    if (view_.IsNull()) return;

    try {
        if (!view_->Camera().IsNull()) {
            view_->Camera()->SetProjectionType(Graphic3d_Camera::Projection_Perspective);
        }
        view_->SetProj(V3d_TypeOfOrientation_Zup_AxoRight);
        if (body_center_.x != 0.0 || body_center_.y != 0.0 || body_center_.z != 0.0) {
            view_->SetAt(body_center_.x, body_center_.y, body_center_.z);
        }
        view_->FitAll(0.08, Standard_False);
        view_->ZFitAll();
        view_->Redraw();

        emit statusMessage("Góc nhìn Isometric (Home View F6)");
    } catch (...) {}
}

void CadViewer::fit_all() {
    if (!view_.IsNull()) {
        try {
            view_->FitAll(0.08, Standard_False);
            view_->ZFitAll();
            view_->Redraw();
        } catch (...) {}
    }
}

void CadViewer::set_body_center(const Point3D& center) {
    body_center_ = center;
}

void CadViewer::select_all_sketch_curves() {
    for (size_t i = 0; i < unbodied_curves_.size(); ++i) {
        selected_curve_indices_.insert(static_cast<int>(i));
    }
    update_curve_visuals();
    emit_paths_update();
    emit statusMessage("Đã chọn tất cả nét 2D sketch làm đường keo.");
}

void CadViewer::clear_sketch_selection() {
    selected_curve_indices_.clear();
    update_curve_visuals();
    emit_paths_update();
    emit statusMessage("Đã bỏ chọn toàn bộ đường keo.");
}

void CadViewer::toggle_sketch_curve_selection(int curve_index) {
    if (curve_index < 0 || curve_index >= static_cast<int>(unbodied_curves_.size())) return;

    if (selected_curve_indices_.contains(curve_index)) {
        selected_curve_indices_.erase(curve_index);
        emit statusMessage(QString("Đã bỏ chọn nét sketch #%1").arg(curve_index + 1));
    } else {
        selected_curve_indices_.insert(curve_index);
        emit statusMessage(QString("Đã chọn nét sketch #%1 làm đường keo").arg(curve_index + 1));
    }

    update_curve_visuals();
    emit_paths_update();
}

GluePathSet CadViewer::get_current_glue_path_set() const {
    GluePathSet ps;
    ps.view = current_view_;
    ps.depth_mm = 0.0;

    if (selected_curve_indices_.empty() || unbodied_curves_.empty()) {
        return ps;
    }

    std::vector<TopoDS_Edge> sel_edges;
    for (int idx : selected_curve_indices_) {
        if (idx >= 0 && idx < static_cast<int>(unbodied_curves_.size())) {
            sel_edges.push_back(unbodied_curves_[idx]);
        }
    }

    if (sel_edges.empty()) return ps;

    try {
        auto curves_3d = ViewProjector::sample_curves(sel_edges);
        auto contours = ViewProjector::project_sketches(curves_3d, current_view_);

        if (!contours.empty()) {
            ps.depth_mm = contours.front().depth_mm;
        }

        for (size_t i = 0; i < contours.size(); ++i) {
            const auto& c = contours[i];
            if (c.points.empty()) continue;

            GluePath gp;
            gp.id = "path_" + std::to_string(i + 1);
            gp.closed = c.closed;
            gp.points = c.points;
            gp.compute_metrics();
            ps.paths.push_back(gp);
        }
    } catch (const std::exception& e) {
        GLUE_LOG_ERROR("CadViewer", std::string("Error computing glue path set: ") + e.what());
    }

    return ps;
}

void CadViewer::emit_paths_update() {
    emit pathsChanged(get_current_glue_path_set());
}

void CadViewer::set_visual_style_shaded_with_edges() {
    if (!ais_body_shape_.IsNull() && !context_.IsNull()) {
        ais_body_shape_->SetDisplayMode(AIS_Shaded);
        ais_body_shape_->Attributes()->SetFaceBoundaryDraw(Standard_True);
        ais_body_shape_->Attributes()->SetFaceBoundaryUpperContinuity(GeomAbs_G1);
        context_->Redisplay(ais_body_shape_, Standard_True);
    }
    emit statusMessage("Kiểu hiển thị: Shaded with Edges (Mặt bóng có viền đen)");
}

void CadViewer::set_visual_style_shaded() {
    if (!ais_body_shape_.IsNull() && !context_.IsNull()) {
        ais_body_shape_->SetDisplayMode(AIS_Shaded);
        ais_body_shape_->Attributes()->SetFaceBoundaryDraw(Standard_False);
        context_->Redisplay(ais_body_shape_, Standard_True);
    }
    emit statusMessage("Kiểu hiển thị: Shaded (Mặt bóng không viền)");
}

void CadViewer::set_visual_style_wireframe() {
    if (!ais_body_shape_.IsNull() && !context_.IsNull()) {
        ais_body_shape_->SetDisplayMode(AIS_WireFrame);
        context_->Redisplay(ais_body_shape_, Standard_True);
    }
    emit statusMessage("Kiểu hiển thị: Wireframe (Khung dây)");
}

void CadViewer::mousePressEvent(QMouseEvent* event) {
    last_mouse_pos_ = event->pos();
    setFocus();

    if (event->button() == Qt::LeftButton) {
        if (f4_orbit_active_ || (event->modifiers() & Qt::ShiftModifier)) {
            // Free orbit mode
            is_rotating_view_ = true;
            if (!view_.IsNull()) {
                view_->StartRotation(event->pos().x(), event->pos().y());
            }
            setCursor(Qt::SizeAllCursor);
        } else {
            // Pick detection
            if (!context_.IsNull() && !view_.IsNull()) {
                try {
                    context_->MoveTo(event->pos().x(), event->pos().y(), view_, Standard_True);
                    context_->SelectDetected();

                    bool picked_sketch = false;
                    for (context_->InitSelected(); context_->MoreSelected(); context_->NextSelected()) {
                        Handle(AIS_InteractiveObject) obj = context_->SelectedInteractive();
                        if (shape_to_curve_idx_.count(obj)) {
                            int curve_idx = shape_to_curve_idx_[obj];
                            toggle_sketch_curve_selection(curve_idx);
                            picked_sketch = true;
                            break;
                        }
                    }

                    if (!picked_sketch) {
                        // Check if clicked body
                        for (context_->InitSelected(); context_->MoreSelected(); context_->NextSelected()) {
                            Handle(AIS_InteractiveObject) obj = context_->SelectedInteractive();
                            if (obj == ais_body_shape_) {
                                emit statusMessage("🚫 Nét trên solid body không được chọn làm đường keo! Chỉ chọn đường 2D sketch màu xanh.");
                                break;
                            }
                        }
                    }
                } catch (...) {}
            }
        }
    } else if (event->button() == Qt::MiddleButton) {
        if (event->modifiers() & Qt::ShiftModifier) {
            // Shift + MMB: Free Orbit
            is_rotating_view_ = true;
            if (!view_.IsNull()) {
                view_->StartRotation(event->pos().x(), event->pos().y());
            }
            setCursor(Qt::SizeAllCursor);
        } else {
            // MMB: Pan
            is_panning_ = true;
            setCursor(Qt::ClosedHandCursor);
        }
    }
}

void CadViewer::mouseReleaseEvent(QMouseEvent* /*event*/) {
    is_panning_ = false;
    is_rotating_view_ = false;
    unsetCursor();
}

void CadViewer::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::LeftButton) {
        fit_all();
    }
}

void CadViewer::mouseMoveEvent(QMouseEvent* event) {
    if (is_panning_ && !view_.IsNull()) {
        int dx = event->pos().x() - last_mouse_pos_.x();
        int dy = event->pos().y() - last_mouse_pos_.y();
        view_->Pan(dx, -dy);
    } else if (is_rotating_view_ && !view_.IsNull()) {
        view_->Rotation(event->pos().x(), event->pos().y());
    } else if (!context_.IsNull() && !view_.IsNull()) {
        try {
            AIS_StatusOfDetection status = context_->MoveTo(event->pos().x(), event->pos().y(), view_, Standard_True);
            if (status != AIS_SOD_Nothing) {
                setCursor(Qt::PointingHandCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
        } catch (...) {}
    }
    last_mouse_pos_ = event->pos();
}

void CadViewer::wheelEvent(QWheelEvent* event) {
    if (!view_.IsNull()) {
        try {
            int x = static_cast<int>(event->position().x());
            int y = static_cast<int>(event->position().y());
            int delta = event->angleDelta().y();

            view_->StartZoomAtPoint(x, y);
            int step = (delta > 0) ? 35 : -35;
            view_->ZoomAtPoint(x, y, x + step, y + step);
        } catch (...) {}
    }
}

void CadViewer::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_F6 || event->key() == Qt::Key_Home) {
        home_view();
    } else if (event->key() == Qt::Key_F4) {
        f4_orbit_active_ = true;
        setCursor(Qt::SizeAllCursor);
    } else if (event->key() == Qt::Key_1) {
        set_standard_projection(StdView::Top);
    } else if (event->key() == Qt::Key_2) {
        set_standard_projection(StdView::Bottom);
    } else if (event->key() == Qt::Key_3) {
        set_standard_projection(StdView::Front);
    } else if (event->key() == Qt::Key_4) {
        set_standard_projection(StdView::Back);
    } else if (event->key() == Qt::Key_5) {
        set_standard_projection(StdView::Left);
    } else if (event->key() == Qt::Key_6) {
        set_standard_projection(StdView::Right);
    } else {
        QWidget::keyPressEvent(event);
    }
}

void CadViewer::keyReleaseEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_F4) {
        f4_orbit_active_ = false;
        unsetCursor();
    } else {
        QWidget::keyReleaseEvent(event);
    }
}

void CadViewer::contextMenuEvent(QContextMenuEvent* event) {
    QMenu menu(this);
    menu.setStyleSheet(
        "QMenu { background-color: #25282c; color: #dcdcdc; border: 1px solid #383e46; padding: 4px; }"
        "QMenu::item { padding: 6px 20px 6px 24px; border-radius: 3px; }"
        "QMenu::item:selected { background-color: #007acc; color: white; }"
        "QMenu::separator { height: 1px; background-color: #383e46; margin: 4px 8px; }"
    );

    auto* sub_views = menu.addMenu("🎯 Chọn Mặt Chiếu (Projection Views)");
    sub_views->addAction("⬇️ Chiếu Bằng (Top View, +Z)", this, [this]() { set_standard_projection(StdView::Top); });
    sub_views->addAction("⬆️ Chiếu Đáy (Bottom View, -Z)", this, [this]() { set_standard_projection(StdView::Bottom); });
    sub_views->addAction("➡️ Chiếu Đứng (Front View, -Y)", this, [this]() { set_standard_projection(StdView::Front); });
    sub_views->addAction("⬅️ Chiếu Sau (Back View, +Y)", this, [this]() { set_standard_projection(StdView::Back); });
    sub_views->addAction("👈 Cạnh Trái (Left View, -X)", this, [this]() { set_standard_projection(StdView::Left); });
    sub_views->addAction("👉 Cạnh Phải (Right View, +X)", this, [this]() { set_standard_projection(StdView::Right); });
    sub_views->addSeparator();
    sub_views->addAction("🏠 Góc nhìn Isometric (Home 3D)", this, &CadViewer::home_view);

    menu.addSeparator();
    menu.addAction("🔍 Zoom Vừa (Fit All)", this, &CadViewer::fit_all);
    menu.addAction("✅ Chọn Tất Cả Sketch", this, &CadViewer::select_all_sketch_curves);
    menu.addAction("❌ Bỏ Chọn Toàn Bộ", this, &CadViewer::clear_sketch_selection);

    menu.addSeparator();
    auto* sub_style = menu.addMenu("🎨 Kiểu Hiển Thị");
    sub_style->addAction("⬛ Shaded with Edges (Mặc định)", this, &CadViewer::set_visual_style_shaded_with_edges);
    sub_style->addAction("⬜ Shaded (Không viền)", this, &CadViewer::set_visual_style_shaded);
    sub_style->addAction("📐 Wireframe (Khung dây)", this, &CadViewer::set_visual_style_wireframe);

    menu.exec(event->globalPos());
}

} // namespace glue
