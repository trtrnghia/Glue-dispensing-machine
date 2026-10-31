#pragma once

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QToolButton>
#include <QLabel>
#include <QButtonGroup>
#include <QGridLayout>
#include <QStackedLayout>
#include <unordered_set>
#include <memory>
#include <vector>

#include "shared_types/geometry_types.hpp"
#include "shared_types/projection_view.hpp"
#include "shared_types/glue_path.hpp"
#include "cad_engine/view_projector.hpp"
#include "cad_engine/step_reader.hpp"

namespace glue {

// Interactive 2D technical drawing canvas for a single orthographic projection view
class SingleViewCanvas : public QWidget {
    Q_OBJECT

public:
    explicit SingleViewCanvas(StdView view, QWidget* parent = nullptr);

    StdView view_type() const { return view_; }
    bool is_active_view() const { return is_active_; }
    void set_active_view(bool active);

    void set_body_projection(const BodyProjection& proj);
    void set_sketch_contours(const std::vector<SketchContour2D>& contours);
    void set_projected_bounds(const Point2D& bmin, const Point2D& bmax);
    void set_show_hidden_lines(bool show);

    void select_all_contours();
    void clear_selection();
    void toggle_contour_selection(int contour_id);

    std::vector<GluePath> get_selected_glue_paths() const;
    const std::unordered_set<int>& selected_contour_ids() const { return selected_ids_; }

    void fit_to_view();

signals:
    void viewActivated(StdView view);
    void selectionChanged();
    void doubleClicked(StdView view);
    void statusMessage(const QString& msg);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    StdView view_;
    bool is_active_ = false;
    bool show_hidden_ = true;

    BodyProjection body_proj_;
    std::vector<SketchContour2D> contours_;
    std::unordered_set<int> selected_ids_;

    Point2D bmin_{-50.0, -50.0};
    Point2D bmax_{50.0, 50.0};

    // Pan & Zoom
    double scale_ = 2.0;       // screen pixels per mm
    QPointF pan_offset_{0, 0};  // widget coordinate offset
    bool is_panning_ = false;
    QPoint last_mouse_pos_;
    int hovered_contour_id_ = -1;

    // Coordinate conversion: CAD 2D (mm) <-> Widget screen (pixels)
    QPointF cad_to_screen(const Point2D& pt) const;
    Point2D screen_to_cad(const QPointF& pt) const;

    int find_nearest_contour(const QPoint& screen_pos, double max_dist_px = 12.0) const;
};

// Main container showing all 6 orthographic views (Grid Mode or Single Maximized View)
class OrthoViewsWidget : public QWidget {
    Q_OBJECT

public:
    explicit OrthoViewsWidget(QWidget* parent = nullptr);
    ~OrthoViewsWidget() override = default;

    void load_step_model(const StepReader& reader);
    void clear();

    StdView active_view() const { return active_view_; }
    void set_active_view(StdView view);

    GluePathSet get_current_glue_path_set() const;
    std::vector<GluePath> get_current_paths() const;

    void set_show_hidden_lines(bool show);
    void fit_all_views();

signals:
    void activeViewChanged(StdView view, const WorkingFace& frame);
    void pathsChanged(const GluePathSet& path_set);
    void statusMessage(const QString& msg);

private slots:
    void onCanvasViewActivated(StdView view);
    void onCanvasSelectionChanged();
    void onCanvasDoubleClicked(StdView view);
    void onViewBtnClicked(int view_id);
    void onSelectAllCurrentView();
    void onClearCurrentView();
    void onToggleHiddenLines();

private:
    StdView active_view_ = StdView::Top;
    bool is_single_view_mode_ = false;
    bool show_hidden_lines_ = true;
    std::string current_source_file_;

    // Navigation bar widgets
    QToolButton* btn_mode_grid_ = nullptr;
    QButtonGroup* view_btn_group_ = nullptr;
    QToolButton* btn_select_all_ = nullptr;
    QToolButton* btn_clear_all_ = nullptr;
    QToolButton* btn_fit_all_ = nullptr;
    QToolButton* btn_toggle_hidden_ = nullptr;
    QLabel* lbl_view_info_ = nullptr;

    // View canvases (indexed by StdView 0..5)
    std::array<SingleViewCanvas*, kStdViewCount> canvases_{};

    QWidget* container_grid_ = nullptr;
    QGridLayout* layout_grid_ = nullptr;
    QStackedLayout* stack_layout_ = nullptr;

    void setup_ui();
    void update_active_view_ui();
    void emit_paths_update();
};

} // namespace glue

