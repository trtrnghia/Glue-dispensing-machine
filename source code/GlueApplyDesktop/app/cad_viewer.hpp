#pragma once
#ifndef GLUE_APP_CAD_VIEWER_HPP
#define GLUE_APP_CAD_VIEWER_HPP

#include <QWidget>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QContextMenuEvent>
#include <QComboBox>
#include <QToolButton>
#include <QLabel>
#include <QHBoxLayout>
#include <memory>
#include <vector>
#include <unordered_set>
#include <map>

#include <AIS_InteractiveContext.hxx>
#include <V3d_Viewer.hxx>
#include <V3d_View.hxx>
#include <AIS_Shape.hxx>
#include <AIS_Trihedron.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Edge.hxx>

#include "shared_types/geometry_types.hpp"
#include "shared_types/working_face.hpp"
#include "shared_types/projection_view.hpp"
#include "shared_types/glue_path.hpp"
#include "shared_types/vision_types.hpp"

namespace glue {

class CadViewer : public QWidget {
    Q_OBJECT

public:
    explicit CadViewer(QWidget* parent = nullptr);
    ~CadViewer() override;

    // Load and display CAD model (Solid body shaded + 2D sketch curves)
    void display_shape(const TopoDS_Shape& body_shape, const std::vector<TopoDS_Edge>& unbodied_curves, bool auto_fit = true);

    // Standard projection view switching (Top, Bottom, Front, Back, Left, Right, Isometric)
    void set_standard_projection(StdView view, bool auto_fit = true);
    void home_view();
    void fit_all();

    StdView current_projection_view() const { return current_view_; }
    bool is_isometric() const { return is_isometric_; }

    // Sketch path selection
    void select_all_sketch_curves();
    void clear_sketch_selection();
    void toggle_sketch_curve_selection(int curve_index);

    GluePathSet get_current_glue_path_set() const;
    const std::vector<TopoDS_Edge>& unbodied_curves() const { return unbodied_curves_; }
    size_t selected_curves_count() const { return selected_curve_indices_.size(); }

    // Visual styles
    void set_visual_style_shaded_with_edges();
    void set_visual_style_shaded();
    void set_visual_style_wireframe();

    // Body center
    void set_body_center(const Point3D& center);

    Handle(AIS_InteractiveContext) context() const { return context_; }
    Handle(V3d_View) v3d_view() const { return view_; }

signals:
    void projectionChanged(StdView view, const WorkingFace& wf);
    void pathsChanged(const GluePathSet& path_set);
    void statusMessage(const QString& msg);

public slots:
    void setViewIndex(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    QPaintEngine* paintEngine() const override { return nullptr; }

private:
    Handle(V3d_Viewer) viewer_;
    Handle(V3d_View) view_;
    Handle(AIS_InteractiveContext) context_;

    // CAD AIS Objects
    Handle(AIS_Shape) ais_body_shape_;
    std::vector<Handle(AIS_Shape)> ais_unbodied_curves_;
    std::map<Handle(AIS_InteractiveObject), int> shape_to_curve_idx_;

    std::vector<TopoDS_Edge> unbodied_curves_;
    std::unordered_set<int> selected_curve_indices_;

    Point3D body_center_ = Point3D(0.0, 0.0, 0.0);
    StdView current_view_ = StdView::Top;
    bool is_isometric_ = false;

    // Mouse Navigation state
    bool is_panning_ = false;
    bool is_rotating_view_ = false;
    bool f4_orbit_active_ = false;
    QPoint last_mouse_pos_;

    void init_occt();
    void update_curve_visuals();
    void emit_paths_update();
};

} // namespace glue

#endif // GLUE_APP_CAD_VIEWER_HPP
