#include "ortho_views_widget.hpp"
#include "shared_types/logger.hpp"

#include <QApplication>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QThreadPool>
#include <QRunnable>
#include <QToolTip>
#include <cmath>
#include <algorithm>

namespace glue {

// ============================================================================
// SingleViewCanvas Implementation
// ============================================================================

SingleViewCanvas::SingleViewCanvas(StdView view, QWidget* parent)
    : QWidget(parent), view_(view) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void SingleViewCanvas::set_active_view(bool active) {
    if (is_active_ != active) {
        is_active_ = active;
        update();
    }
}

void SingleViewCanvas::set_body_projection(const BodyProjection& proj) {
    body_proj_ = proj;
    update();
}

void SingleViewCanvas::set_sketch_contours(const std::vector<SketchContour2D>& contours) {
    contours_ = contours;
    selected_ids_.clear();
    hovered_contour_id_ = -1;
    update();
}

void SingleViewCanvas::set_projected_bounds(const Point2D& bmin, const Point2D& bmax) {
    bmin_ = bmin;
    bmax_ = bmax;
    fit_to_view();
}

void SingleViewCanvas::set_show_hidden_lines(bool show) {
    if (show_hidden_ != show) {
        show_hidden_ = show;
        update();
    }
}

void SingleViewCanvas::fit_to_view() {
    double cad_w = std::max(1.0, bmax_.x - bmin_.x);
    double cad_h = std::max(1.0, bmax_.y - bmin_.y);

    double avail_w = std::max(20.0, width() - 60.0);
    double avail_h = std::max(20.0, height() - 60.0);

    scale_ = std::min(avail_w / cad_w, avail_h / cad_h);
    scale_ = std::max(0.01, std::min(scale_, 100.0));

    double cad_cx = (bmin_.x + bmax_.x) * 0.5;
    double cad_cy = (bmin_.y + bmax_.y) * 0.5;

    pan_offset_.setX((width() * 0.5) - (cad_cx * scale_));
    pan_offset_.setY((height() * 0.5) + (cad_cy * scale_));

    update();
}

void SingleViewCanvas::resizeEvent(QResizeEvent* /*event*/) {
    // Keep centering on resize
    double cad_cx = (bmin_.x + bmax_.x) * 0.5;
    double cad_cy = (bmin_.y + bmax_.y) * 0.5;
    pan_offset_.setX((width() * 0.5) - (cad_cx * scale_));
    pan_offset_.setY((height() * 0.5) + (cad_cy * scale_));
}

QPointF SingleViewCanvas::cad_to_screen(const Point2D& pt) const {
    return QPointF(pan_offset_.x() + (pt.x * scale_),
                   pan_offset_.y() - (pt.y * scale_));
}

Point2D SingleViewCanvas::screen_to_cad(const QPointF& pt) const {
    return Point2D((pt.x() - pan_offset_.x()) / scale_,
                   (pan_offset_.y() - pt.y()) / scale_);
}

void SingleViewCanvas::select_all_contours() {
    selected_ids_.clear();
    for (const auto& c : contours_) {
        selected_ids_.insert(c.id);
    }
    update();
    emit selectionChanged();
}

void SingleViewCanvas::clear_selection() {
    selected_ids_.clear();
    update();
    emit selectionChanged();
}

void SingleViewCanvas::toggle_contour_selection(int contour_id) {
    if (selected_ids_.count(contour_id)) {
        selected_ids_.erase(contour_id);
    } else {
        selected_ids_.insert(contour_id);
    }
    update();
    emit selectionChanged();
}

std::vector<GluePath> SingleViewCanvas::get_selected_glue_paths() const {
    std::vector<GluePath> paths;
    int idx = 1;

    for (const auto& c : contours_) {
        if (!selected_ids_.count(c.id)) continue;
        if (c.points.size() < 2) continue;

        GluePath gp;
        gp.id = "path_" + std::to_string(idx++);
        gp.closed = c.closed;
        gp.points = c.points;
        gp.compute_metrics();
        paths.push_back(std::move(gp));
    }
    return paths;
}

// Distance from point to line segment
static double point_to_segment_distance(const QPointF& p, const QPointF& a, const QPointF& b) {
    double dx = b.x() - a.x();
    double dy = b.y() - a.y();
    double len_sq = dx * dx + dy * dy;
    if (len_sq < 1e-6) {
        return std::hypot(p.x() - a.x(), p.y() - a.y());
    }
    double t = std::max(0.0, std::min(1.0, ((p.x() - a.x()) * dx + (p.y() - a.y()) * dy) / len_sq));
    QPointF proj(a.x() + t * dx, a.y() + t * dy);
    return std::hypot(p.x() - proj.x(), p.y() - proj.y());
}

int SingleViewCanvas::find_nearest_contour(const QPoint& screen_pos, double max_dist_px) const {
    QPointF sp(screen_pos);
    int best_id = -1;
    double best_dist = max_dist_px;

    for (const auto& c : contours_) {
        if (c.points.size() < 2) continue;
        for (size_t i = 1; i < c.points.size(); ++i) {
            QPointF p1 = cad_to_screen(c.points[i - 1]);
            QPointF p2 = cad_to_screen(c.points[i]);
            double d = point_to_segment_distance(sp, p1, p2);
            if (d < best_dist) {
                best_dist = d;
                best_id = c.id;
            }
        }
    }
    return best_id;
}

void SingleViewCanvas::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 1. Technical Drawing Canvas Background
    QColor bg_color = is_active_ ? QColor(20, 24, 30) : QColor(16, 18, 22);
    painter.fillRect(rect(), bg_color);

    // Border: active view highlighted with accent blue
    if (is_active_) {
        painter.setPen(QPen(QColor(0, 122, 204), 2));
    } else {
        painter.setPen(QPen(QColor(45, 52, 60), 1));
    }
    painter.drawRect(rect().adjusted(0, 0, -1, -1));

    // 2. Render Solid Body Lines (Hidden Lines first)
    if (show_hidden_ && !body_proj_.hidden.empty()) {
        QPen hidden_pen(QColor(70, 78, 90), 1.0, Qt::DashLine);
        painter.setPen(hidden_pen);
        for (const auto& poly : body_proj_.hidden) {
            if (poly.size() < 2) continue;
            for (size_t i = 1; i < poly.size(); ++i) {
                painter.drawLine(cad_to_screen(poly[i - 1]), cad_to_screen(poly[i]));
            }
        }
    }

    // Solid Body Visible Lines (Technical Drawing Outline)
    if (!body_proj_.visible.empty()) {
        QPen visible_pen(QColor(140, 155, 175), 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(visible_pen);
        for (const auto& poly : body_proj_.visible) {
            if (poly.size() < 2) continue;
            for (size_t i = 1; i < poly.size(); ++i) {
                painter.drawLine(cad_to_screen(poly[i - 1]), cad_to_screen(poly[i]));
            }
        }
    }

    // 3. Render 2D Sketch Curves (Unselected vs Selected Dispensing Paths)
    for (const auto& c : contours_) {
        if (c.points.size() < 2) continue;

        bool is_selected = selected_ids_.count(c.id) > 0;
        bool is_hovered = (c.id == hovered_contour_id_);

        QColor stroke_color;
        double stroke_width;

        if (is_selected) {
            stroke_color = QColor(255, 214, 0); // Gold / Bright Amber for selected dispensing paths
            stroke_width = is_hovered ? 4.5 : 3.5;
        } else if (is_hovered) {
            stroke_color = QColor(118, 255, 3); // Neon lime highlight on hover
            stroke_width = 3.0;
        } else {
            stroke_color = QColor(0, 229, 255); // Vibrant Cyan for unselected 2D sketch paths
            stroke_width = 2.0;
        }

        QPen pen(stroke_color, stroke_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);

        // Draw polyline segments
        for (size_t i = 1; i < c.points.size(); ++i) {
            QPointF p1 = cad_to_screen(c.points[i - 1]);
            QPointF p2 = cad_to_screen(c.points[i]);
            painter.drawLine(p1, p2);
        }

        // Draw Selected Path Annotations (Direction arrows, Start marker, Centroid crosshair)
        if (is_selected) {
            // Direction arrows along the path
            painter.setPen(QPen(QColor(255, 255, 255), 1.5));
            for (size_t i = 1; i < c.points.size(); ++i) {
                QPointF p1 = cad_to_screen(c.points[i - 1]);
                QPointF p2 = cad_to_screen(c.points[i]);
                double seg_len = std::hypot(p2.x() - p1.x(), p2.y() - p1.y());
                if (seg_len > 25.0) {
                    QPointF mid = (p1 + p2) * 0.5;
                    double angle = std::atan2(p2.y() - p1.y(), p2.x() - p1.x());
                    double arrow_sz = 6.0;
                    QPointF left(mid.x() - arrow_sz * std::cos(angle - 0.5), mid.y() - arrow_sz * std::sin(angle - 0.5));
                    QPointF right(mid.x() - arrow_sz * std::cos(angle + 0.5), mid.y() - arrow_sz * std::sin(angle + 0.5));
                    painter.drawLine(mid, left);
                    painter.drawLine(mid, right);
                }
            }

            // Start point marker (Green dot)
            QPointF start_pt = cad_to_screen(c.points.front());
            painter.setBrush(QColor(0, 230, 118));
            painter.setPen(QPen(QColor(255, 255, 255), 1.5));
            painter.drawEllipse(start_pt, 4.5, 4.5);

            // Centroid Crosshair
            Point2D cent = (c.bb_min + c.bb_max) * 0.5;
            QPointF sc_cent = cad_to_screen(cent);
            painter.setPen(QPen(QColor(255, 100, 0), 1.5, Qt::DashLine));
            painter.drawLine(sc_cent.x() - 8, sc_cent.y(), sc_cent.x() + 8, sc_cent.y());
            painter.drawLine(sc_cent.x(), sc_cent.y() - 8, sc_cent.x(), sc_cent.y() + 8);
        }
    }

    // 4. Header Badges & View Title
    painter.setFont(QFont("Segoe UI", 10, QFont::Bold));

    // View Name Badge
    QString name_vi = std_view_name_vi(view_);
    QString name_en = std_view_name_en(view_);
    QString header = QString("%1 (%2)").arg(name_vi, name_en);

    QRect title_rect(10, 8, 220, 24);
    painter.setPen(is_active_ ? QColor(88, 166, 255) : QColor(160, 175, 195));
    painter.drawText(title_rect, Qt::AlignLeft | Qt::AlignVCenter, header);

    // Active Dispensing Plane Badge
    if (is_active_) {
        QRect badge_rect(width() - 170, 8, 160, 22);
        painter.setBrush(QColor(0, 122, 204, 180));
        painter.setPen(QPen(QColor(88, 166, 255), 1));
        painter.drawRoundedRect(badge_rect, 4, 4);

        painter.setPen(Qt::white);
        painter.setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter.drawText(badge_rect, Qt::AlignCenter, "🎯 MẶT BƠM KEO");
    }

    // Bottom Stats: Contours count & selection
    painter.setFont(QFont("Segoe UI", 8));
    painter.setPen(QColor(110, 120, 135));
    int total_sketches = static_cast<int>(contours_.size());
    int sel_sketches = static_cast<int>(selected_ids_.size());
    QString stats = QString("2D Sketch: %1 | Đã chọn: %2 path")
        .arg(total_sketches)
        .arg(sel_sketches);
    painter.drawText(QRect(10, height() - 22, width() - 20, 18), Qt::AlignLeft | Qt::AlignVCenter, stats);
}

void SingleViewCanvas::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        int hit_id = find_nearest_contour(event->pos());
        if (hit_id >= 0) {
            // Clicked a 2D sketch curve -> Toggle selection as path
            toggle_contour_selection(hit_id);
            if (!is_active_) {
                set_active_view(true);
                emit viewActivated(view_);
            }
            emit statusMessage(QString("Đã chọn/bỏ chọn Sketch Path #%1 trên mặt %2")
                .arg(hit_id + 1)
                .arg(std_view_name_vi(view_)));
        } else {
            // Clicked empty area / solid body -> Activate this view as active dispensing plane
            if (!is_active_) {
                set_active_view(true);
                emit viewActivated(view_);
                emit statusMessage(QString("Đã chọn mặt phẳng chiếu: %1 làm mặt bơm keo")
                    .arg(std_view_name_vi(view_)));
            }
        }
    } else if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        is_panning_ = true;
        last_mouse_pos_ = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }
}

void SingleViewCanvas::mouseMoveEvent(QMouseEvent* event) {
    if (is_panning_) {
        QPoint delta = event->pos() - last_mouse_pos_;
        pan_offset_ += QPointF(delta);
        last_mouse_pos_ = event->pos();
        update();
        return;
    }

    // Hover detection over 2D sketch curves
    int hit_id = find_nearest_contour(event->pos());
    if (hit_id != hovered_contour_id_) {
        hovered_contour_id_ = hit_id;
        if (hovered_contour_id_ >= 0) {
            setCursor(Qt::PointingHandCursor);
            bool is_sel = selected_ids_.count(hovered_contour_id_) > 0;
            QToolTip::showText(event->globalPosition().toPoint(),
                QString("⚡ 2D Sketch Path #%1\n%2")
                    .arg(hovered_contour_id_ + 1)
                    .arg(is_sel ? "✓ Đã chọn làm đường keo (Nhấp để hủy)" : "+ Nhấp để chọn làm đường keo"),
                this);
        } else {
            unsetCursor();
            QToolTip::hideText();
        }
        update();
    }
}

void SingleViewCanvas::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        is_panning_ = false;
        unsetCursor();
    }
}

void SingleViewCanvas::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked(view_);
    } else if (event->button() == Qt::MiddleButton) {
        fit_to_view();
    }
}

void SingleViewCanvas::wheelEvent(QWheelEvent* event) {
    double factor = (event->angleDelta().y() > 0) ? 1.15 : 0.87;

    QPointF mouse_pos = event->position();
    Point2D cad_before = screen_to_cad(mouse_pos);

    scale_ = std::max(0.01, std::min(scale_ * factor, 200.0));

    // Keep point under cursor invariant during zoom
    pan_offset_.setX(mouse_pos.x() - (cad_before.x * scale_));
    pan_offset_.setY(mouse_pos.y() + (cad_before.y * scale_));

    update();
}

// ============================================================================
// OrthoViewsWidget Implementation
// ============================================================================

OrthoViewsWidget::OrthoViewsWidget(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void OrthoViewsWidget::setup_ui() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(0, 0, 0, 0);
    main_layout->setSpacing(0);

    // Top Navigation & Control Toolbar
    auto* toolbar = new QWidget(this);
    toolbar->setStyleSheet("background-color: #20242a; border-bottom: 1px solid #333a44;");
    auto* tb_layout = new QHBoxLayout(toolbar);
    tb_layout->setContentsMargins(8, 6, 8, 6);
    tb_layout->setSpacing(6);

    btn_mode_grid_ = new QToolButton(toolbar);
    btn_mode_grid_->setText("⊞ 6 Mặt Chiếu (Grid)");
    btn_mode_grid_->setCheckable(true);
    btn_mode_grid_->setChecked(true);
    btn_mode_grid_->setToolTip("Xem đồng thời 6 mặt chiếu chuẩn (Nhấp đúp vào mặt để phóng to)");
    tb_layout->addWidget(btn_mode_grid_);

    view_btn_group_ = new QButtonGroup(this);
    view_btn_group_->setExclusive(true);

    auto add_view_btn = [&](StdView v, const QString& label) {
        auto* btn = new QToolButton(toolbar);
        btn->setText(label);
        btn->setCheckable(true);
        btn->setToolTip(QString("Chọn mặt chiếu %1 làm mặt bơm keo").arg(std_view_name_vi(v)));
        view_btn_group_->addButton(btn, static_cast<int>(v));
        tb_layout->addWidget(btn);
    };

    add_view_btn(StdView::Front, "Chiếu Đứng (Front)");
    add_view_btn(StdView::Top, "Chiếu Bằng (Top)");
    add_view_btn(StdView::Right, "Cạnh Phải (Right)");
    add_view_btn(StdView::Left, "Cạnh Trái (Left)");
    add_view_btn(StdView::Back, "Chiếu Sau (Back)");
    add_view_btn(StdView::Bottom, "Chiếu Đáy (Bottom)");

    tb_layout->addSpacing(12);

    btn_select_all_ = new QToolButton(toolbar);
    btn_select_all_->setText("✓ Chọn tất cả Sketch");
    btn_select_all_->setToolTip("Tự động chọn toàn bộ các đường 2D sketch trên mặt chiếu hiện tại làm đường keo");
    tb_layout->addWidget(btn_select_all_);

    btn_clear_all_ = new QToolButton(toolbar);
    btn_clear_all_->setText("✗ Bỏ chọn");
    btn_clear_all_->setToolTip("Bỏ chọn toàn bộ đường keo trên mặt chiếu này");
    tb_layout->addWidget(btn_clear_all_);

    btn_fit_all_ = new QToolButton(toolbar);
    btn_fit_all_->setText("🔍 Zoom Fit");
    btn_fit_all_->setToolTip("Căn chỉnh kích thước hiển thị vừa màn hình");
    tb_layout->addWidget(btn_fit_all_);

    btn_toggle_hidden_ = new QToolButton(toolbar);
    btn_toggle_hidden_->setText("👁 Nét khuất");
    btn_toggle_hidden_->setCheckable(true);
    btn_toggle_hidden_->setChecked(true);
    btn_toggle_hidden_->setToolTip("Bật/Tắt hiển thị nét đứt khuất (Hidden lines)");
    tb_layout->addWidget(btn_toggle_hidden_);

    tb_layout->addStretch();

    lbl_view_info_ = new QLabel("🎯 Mặt bơm keo: Chiếu Bằng (Top +Z)", toolbar);
    lbl_view_info_->setStyleSheet("color: #ffd600; font-weight: bold; font-size: 12px; margin-right: 8px;");
    tb_layout->addWidget(lbl_view_info_);

    main_layout->addWidget(toolbar);

    // Create 6 Canvases
    for (int i = 0; i < kStdViewCount; ++i) {
        StdView v = static_cast<StdView>(i);
        canvases_[i] = new SingleViewCanvas(v, this);
        connect(canvases_[i], &SingleViewCanvas::viewActivated, this, &OrthoViewsWidget::onCanvasViewActivated);
        connect(canvases_[i], &SingleViewCanvas::selectionChanged, this, &OrthoViewsWidget::onCanvasSelectionChanged);
        connect(canvases_[i], &SingleViewCanvas::doubleClicked, this, &OrthoViewsWidget::onCanvasDoubleClicked);
        connect(canvases_[i], &SingleViewCanvas::statusMessage, this, &OrthoViewsWidget::statusMessage);
    }

    // Center Container with Stack Layout (Page 0: 6-Grid, Page 1..6: Individual views)
    auto* center_widget = new QWidget(this);
    stack_layout_ = new QStackedLayout(center_widget);
    stack_layout_->setContentsMargins(4, 4, 4, 4);

    // Page 0: 2x3 Balanced Grid Layout
    container_grid_ = new QWidget(center_widget);
    layout_grid_ = new QGridLayout(container_grid_);
    layout_grid_->setContentsMargins(0, 0, 0, 0);
    layout_grid_->setSpacing(4);

    // Row 0: Front (0), Top (4), Right (3)
    layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Front)], 0, 0);
    layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Top)], 0, 1);
    layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Right)], 0, 2);

    // Row 1: Back (1), Bottom (5), Left (2)
    layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Back)], 1, 0);
    layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Bottom)], 1, 1);
    layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Left)], 1, 2);

    stack_layout_->addWidget(container_grid_);

    main_layout->addWidget(center_widget, 1);

    // Connect Toolbar Signals
    connect(btn_mode_grid_, &QToolButton::clicked, this, [this]() {
        is_single_view_mode_ = false;
        stack_layout_->setCurrentIndex(0);
        btn_mode_grid_->setChecked(true);
        if (auto* b = view_btn_group_->checkedButton()) {
            view_btn_group_->setExclusive(false);
            b->setChecked(false);
            view_btn_group_->setExclusive(true);
        }
        for (auto* c : canvases_) c->fit_to_view();
    });

    connect(view_btn_group_, &QButtonGroup::idClicked, this, &OrthoViewsWidget::onViewBtnClicked);
    connect(btn_select_all_, &QToolButton::clicked, this, &OrthoViewsWidget::onSelectAllCurrentView);
    connect(btn_clear_all_, &QToolButton::clicked, this, &OrthoViewsWidget::onClearCurrentView);
    connect(btn_fit_all_, &QToolButton::clicked, this, &OrthoViewsWidget::fit_all_views);
    connect(btn_toggle_hidden_, &QToolButton::clicked, this, &OrthoViewsWidget::onToggleHiddenLines);

    set_active_view(StdView::Top);
}

void OrthoViewsWidget::set_active_view(StdView view) {
    active_view_ = view;
    for (int i = 0; i < kStdViewCount; ++i) {
        canvases_[i]->set_active_view(static_cast<StdView>(i) == active_view_);
    }
    update_active_view_ui();
    emit activeViewChanged(active_view_, std_view_frame(active_view_));
    emit_paths_update();
}

void OrthoViewsWidget::update_active_view_ui() {
    QString name_vi = std_view_name_vi(active_view_);
    QString name_en = std_view_name_en(active_view_);
    WorkingFace frame = std_view_frame(active_view_);

    auto paths = get_current_paths();
    double total_len = 0.0;
    for (const auto& p : paths) total_len += p.length_mm;

    lbl_view_info_->setText(QString("🎯 Mặt bơm keo: %1 (%2) [Normal: (%3, %4, %5)] | Đã chọn: %6 path (L=%7 mm)")
        .arg(name_vi)
        .arg(name_en)
        .arg(frame.normal.x, 0, 'f', 1)
        .arg(frame.normal.y, 0, 'f', 1)
        .arg(frame.normal.z, 0, 'f', 1)
        .arg(paths.size())
        .arg(total_len, 0, 'f', 1));
}

void OrthoViewsWidget::onCanvasViewActivated(StdView view) {
    set_active_view(view);
}

void OrthoViewsWidget::onCanvasSelectionChanged() {
    update_active_view_ui();
    emit_paths_update();
}

void OrthoViewsWidget::onCanvasDoubleClicked(StdView view) {
    set_active_view(view);
    if (!is_single_view_mode_) {
        // Switch to single view mode: remove widget from grid and add to stack
        is_single_view_mode_ = true;
        btn_mode_grid_->setChecked(false);
        if (auto* btn = view_btn_group_->button(static_cast<int>(view))) {
            btn->setChecked(true);
        }
        SingleViewCanvas* canvas = canvases_[static_cast<int>(view)];
        stack_layout_->addWidget(canvas);
        stack_layout_->setCurrentWidget(canvas);
        canvas->fit_to_view();
    } else {
        // Return to 6-grid mode
        is_single_view_mode_ = false;
        btn_mode_grid_->setChecked(true);
        // Put canvas back into grid
        layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Front)], 0, 0);
        layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Top)], 0, 1);
        layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Right)], 0, 2);
        layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Back)], 1, 0);
        layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Bottom)], 1, 1);
        layout_grid_->addWidget(canvases_[static_cast<int>(StdView::Left)], 1, 2);

        stack_layout_->setCurrentIndex(0);
        for (auto* c : canvases_) c->fit_to_view();
    }
}

void OrthoViewsWidget::onViewBtnClicked(int view_id) {
    StdView v = static_cast<StdView>(view_id);
    set_active_view(v);

    is_single_view_mode_ = true;
    btn_mode_grid_->setChecked(false);

    SingleViewCanvas* canvas = canvases_[view_id];
    stack_layout_->addWidget(canvas);
    stack_layout_->setCurrentWidget(canvas);
    canvas->fit_to_view();
}

void OrthoViewsWidget::onSelectAllCurrentView() {
    canvases_[static_cast<int>(active_view_)]->select_all_contours();
}

void OrthoViewsWidget::onClearCurrentView() {
    canvases_[static_cast<int>(active_view_)]->clear_selection();
}

void OrthoViewsWidget::onToggleHiddenLines() {
    show_hidden_lines_ = btn_toggle_hidden_->isChecked();
    for (auto* c : canvases_) {
        c->set_show_hidden_lines(show_hidden_lines_);
    }
}

void OrthoViewsWidget::fit_all_views() {
    for (auto* c : canvases_) {
        c->fit_to_view();
    }
}

GluePathSet OrthoViewsWidget::get_current_glue_path_set() const {
    GluePathSet ps;
    ps.view = active_view_;
    ps.source_file = current_source_file_;
    ps.paths = canvases_[static_cast<int>(active_view_)]->get_selected_glue_paths();
    return ps;
}

std::vector<GluePath> OrthoViewsWidget::get_current_paths() const {
    return canvases_[static_cast<int>(active_view_)]->get_selected_glue_paths();
}

void OrthoViewsWidget::emit_paths_update() {
    emit pathsChanged(get_current_glue_path_set());
}

void OrthoViewsWidget::clear() {
    current_source_file_.clear();
    for (auto* c : canvases_) {
        c->set_body_projection(BodyProjection());
        c->set_sketch_contours({});
    }
    update_active_view_ui();
}

void OrthoViewsWidget::load_step_model(const StepReader& reader) {
    current_source_file_ = reader.info().filepath;

    // 1. Immediately sample 3D sketch curves (unbodied curves)
    auto curves_3d = ViewProjector::sample_curves(reader.unbodied_curves());
    GLUE_LOG_INFO("OrthoViewsWidget", "Sampled " + std::to_string(curves_3d.size()) + " free 2D/3D sketch curves.");

    // 2. Project sketches into all 6 views and set bounds immediately (< 2ms total!)
    for (int i = 0; i < kStdViewCount; ++i) {
        StdView v = static_cast<StdView>(i);
        auto contours = ViewProjector::project_sketches(curves_3d, v);
        canvases_[i]->set_sketch_contours(contours);

        Point2D bmin, bmax;
        ViewProjector::projected_bounds(reader.info().bbox_min, reader.info().bbox_max, v, bmin, bmax);
        canvases_[i]->set_projected_bounds(bmin, bmax);
    }

    // Auto-select all sketch contours on the Top view if available
    canvases_[static_cast<int>(active_view_)]->select_all_contours();
    update_active_view_ui();

    // 3. Asynchronously compute HLR for the solid body in background thread pool!
    TopoDS_Shape body = reader.body_shape();
    if (!body.IsNull()) {
        struct HlrTask : public QRunnable {
            TopoDS_Shape body_shape;
            StdView view;
            SingleViewCanvas* target_canvas;
            bool compute_hidden;

            void run() override {
                ProjectionOptions opt;
                opt.compute_hidden = compute_hidden;
                BodyProjection proj = ViewProjector::project_body(body_shape, view, opt);

                QMetaObject::invokeMethod(target_canvas, [this, proj]() {
                    target_canvas->set_body_projection(proj);
                }, Qt::QueuedConnection);
            }
        };

        for (int i = 0; i < kStdViewCount; ++i) {
            auto* task = new HlrTask();
            task->body_shape = body;
            task->view = static_cast<StdView>(i);
            task->target_canvas = canvases_[i];
            task->compute_hidden = show_hidden_lines_;
            task->setAutoDelete(true);
            QThreadPool::globalInstance()->start(task);
        }
    }
}

} // namespace glue

