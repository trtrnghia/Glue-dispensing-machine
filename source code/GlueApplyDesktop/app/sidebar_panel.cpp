#include "sidebar_panel.hpp"
#include "cad_engine/dxf_exporter.hpp"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QApplication>
#include <QClipboard>

namespace glue {

SidebarPanel::SidebarPanel(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void SidebarPanel::setup_ui() {
    auto* outer_layout = new QVBoxLayout(this);
    outer_layout->setContentsMargins(4, 4, 4, 4);
    outer_layout->setSpacing(6);

    main_tabs_ = new QTabWidget(this);
    main_tabs_->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #1E293B; background-color: #0B0F19; border-radius: 6px; }"
        "QTabBar::tab { background-color: #0F172A; color: #94A3B8; border: 1px solid #1E293B; padding: 7px 12px; font-weight: bold; font-size: 11px; border-top-left-radius: 5px; border-top-right-radius: 5px; margin-right: 3px; }"
        "QTabBar::tab:selected { background-color: #1E293B; color: #38BDF8; border-top: 2px solid #38BDF8; }"
        "QTabBar::tab:hover:!selected { background-color: #1A2234; color: #F1F5F9; }"
    );

    // ========================================================
    // TAB 1: 🎯 MẶT KEO & QUỸ ĐẠO (CAD & Dispense Path)
    // ========================================================
    auto* tab1_scroll = new QScrollArea(main_tabs_);
    tab1_scroll->setWidgetResizable(true);
    tab1_scroll->setFrameShape(QFrame::NoFrame);
    tab1_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* container_tab1 = new QWidget(tab1_scroll);
    auto* lay_tab1 = new QVBoxLayout(container_tab1);
    lay_tab1->setSpacing(10);
    lay_tab1->setContentsMargins(6, 6, 6, 6);

    // 1. MÔ HÌNH CAD (STEP Model)
    auto* grp_model = new QGroupBox("📁 Mô Hình CAD (STEP Model)", container_tab1);
    auto* form_model = new QFormLayout(grp_model);
    form_model->setSpacing(6);
    form_model->setContentsMargins(8, 12, 8, 8);

    edit_job_name_ = new QLineEdit("glue_dispense_job", grp_model);
    edit_job_name_->setPlaceholderText("Nhập tên mã linh kiện / job");

    edit_step_path_ = new QLineEdit(grp_model);
    edit_step_path_->setReadOnly(true);
    edit_step_path_->setPlaceholderText("Chưa chọn file STEP");

    btn_open_step_ = new QPushButton("📂 Browse STEP...", grp_model);
    btn_open_step_->setStyleSheet(
        "QPushButton { background-color: #0284C7; color: white; font-weight: bold; border-radius: 4px; padding: 5px 10px; font-size: 11px; }"
        "QPushButton:hover { background-color: #0369A1; }"
        "QPushButton:pressed { background-color: #075985; }"
    );

    auto* h_step = new QHBoxLayout();
    h_step->setSpacing(4);
    h_step->addWidget(edit_step_path_, 1);
    h_step->addWidget(btn_open_step_, 0);

    lbl_solids_ = new QLabel("Chưa nạp", grp_model);
    lbl_solids_->setStyleSheet("background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 2px 6px; color: #38BDF8; font-weight: 600; font-size: 11px;");

    lbl_sketch_curves_ = new QLabel("0 nét 2D sketch", grp_model);
    lbl_sketch_curves_->setStyleSheet("background-color: #064E3B; border: 1px solid #059669; border-radius: 4px; padding: 2px 6px; color: #34D399; font-weight: bold; font-size: 11px;");

    lbl_body_edges_ = new QLabel("0 nét body (Chỉ tham chiếu)", grp_model);
    lbl_body_edges_->setStyleSheet("background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 2px 6px; color: #94A3B8; font-size: 11px;");

    lbl_bbox_ = new QLabel("-", grp_model);
    lbl_bbox_->setStyleSheet("background-color: #0B0F19; border: 1px solid #334155; border-radius: 4px; padding: 3px 6px; font-family: Consolas, monospace; color: #CBD5E1; font-size: 10px;");

    form_model->addRow("Tên Job / Phôi:", edit_job_name_);
    form_model->addRow("File CAD:", h_step);
    form_model->addRow("Khối Solid:", lbl_solids_);
    form_model->addRow("Nét 2D Sketch:", lbl_sketch_curves_);
    form_model->addRow("Nét Solid Body:", lbl_body_edges_);
    form_model->addRow("Bounding Box:", lbl_bbox_);
    lay_tab1->addWidget(grp_model);

    // 2. MẶT BƠM KEO (Dispensing Plane)
    auto* grp_plane = new QGroupBox("🎯 Mặt Bơm Keo (Dispensing Plane)", container_tab1);
    auto* plane_layout = new QVBoxLayout(grp_plane);
    plane_layout->setSpacing(6);
    plane_layout->setContentsMargins(8, 12, 8, 8);

    auto* grid_views = new QGridLayout();
    grid_views->setSpacing(4);

    btn_view_top_ = new QPushButton("⬇️ Bằng (+Z)", grp_plane);
    btn_view_bottom_ = new QPushButton("⬆️ Đáy (-Z)", grp_plane);
    btn_view_front_ = new QPushButton("➡️ Đứng (-Y)", grp_plane);
    btn_view_back_ = new QPushButton("⬅️ Sau (+Y)", grp_plane);
    btn_view_left_ = new QPushButton("👈 Trái (-X)", grp_plane);
    btn_view_right_ = new QPushButton("👉 Phải (+X)", grp_plane);
    btn_view_iso_ = new QPushButton("🏠 Góc nhìn Isometric (Home 3D)", grp_plane);

    view_buttons_ = {btn_view_top_, btn_view_bottom_, btn_view_front_, btn_view_back_, btn_view_left_, btn_view_right_, btn_view_iso_};

    for (auto* b : view_buttons_) {
        b->setStyleSheet(
            "QPushButton { background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 5px 3px; font-weight: 500; font-size: 11px; text-align: center; color: #E2E8F0; }"
            "QPushButton:hover { background-color: #334155; border-color: #38BDF8; color: #FFFFFF; }"
            "QPushButton:pressed { background-color: #0369A1; }"
        );
    }

    grid_views->addWidget(btn_view_top_, 0, 0);
    grid_views->addWidget(btn_view_bottom_, 0, 1);
    grid_views->addWidget(btn_view_front_, 1, 0);
    grid_views->addWidget(btn_view_back_, 1, 1);
    grid_views->addWidget(btn_view_left_, 2, 0);
    grid_views->addWidget(btn_view_right_, 2, 1);
    grid_views->addWidget(btn_view_iso_, 3, 0, 1, 2);
    plane_layout->addLayout(grid_views);

    // Dropdown (synchronized)
    combo_views_ = new QComboBox(grp_plane);
    combo_views_->addItem("⬇️ Chiếu Bằng (Top View, +Z)");
    combo_views_->addItem("⬆️ Chiếu Đáy (Bottom View, -Z)");
    combo_views_->addItem("➡️ Chiếu Đứng (Front View, -Y)");
    combo_views_->addItem("⬅️ Chiếu Sau (Back View, +Y)");
    combo_views_->addItem("👈 Cạnh Trái (Left View, -X)");
    combo_views_->addItem("👉 Cạnh Phải (Right View, +X)");
    combo_views_->addItem("🏠 Góc nhìn Isometric (Home 3D)");
    combo_views_->setStyleSheet("font-weight: 600; padding: 4px; font-size: 11px;");
    plane_layout->addWidget(combo_views_);

    auto* form_plane_info = new QFormLayout();
    form_plane_info->setSpacing(4);
    lbl_plane_normal_ = new QLabel("(0.000, 0.000, 1.000)", grp_plane);
    lbl_plane_normal_->setStyleSheet("font-family: Consolas, monospace; color: #38BDF8; font-weight: bold; font-size: 11px;");
    lbl_plane_depth_ = new QLabel("0.000 mm", grp_plane);
    lbl_plane_depth_->setStyleSheet("font-family: Consolas, monospace; color: #E2E8F0; font-size: 11px;");

    form_plane_info->addRow("Pháp tuyến (Normal):", lbl_plane_normal_);
    form_plane_info->addRow("Vị trí chiều sâu (Depth):", lbl_plane_depth_);
    plane_layout->addLayout(form_plane_info);
    lay_tab1->addWidget(grp_plane);

    // 3. ĐƯỜNG KEO 2D SKETCH (Dispense Path)
    auto* grp_path = new QGroupBox("📍 Quỹ Đạo Keo 2D Sketch (Dispense Path)", container_tab1);
    auto* path_layout = new QVBoxLayout(grp_path);
    path_layout->setSpacing(6);
    path_layout->setContentsMargins(8, 12, 8, 8);

    lbl_selected_paths_ = new QLabel("Chưa chọn nét keo nào", grp_path);
    lbl_selected_paths_->setAlignment(Qt::AlignCenter);
    lbl_selected_paths_->setStyleSheet(
        "background-color: #451A03; border: 1px solid #B45309; border-radius: 4px; padding: 4px 8px; color: #FBBF24; font-weight: bold; font-size: 11px;"
    );
    path_layout->addWidget(lbl_selected_paths_);

    auto* grid_metrics = new QGridLayout();
    grid_metrics->setSpacing(5);

    lbl_center_coords_ = new QLabel("(0.000, 0.000) mm", grp_path);
    lbl_center_coords_->setStyleSheet("font-family: Consolas, monospace; font-weight: bold; color: #38BDF8; font-size: 11px;");

    lbl_total_length_ = new QLabel("0.000 mm", grp_path);
    lbl_total_length_->setStyleSheet("font-family: Consolas, monospace; font-weight: bold; color: #34D399; font-size: 11px;");

    lbl_principal_angle_ = new QLabel("0.00°", grp_path);
    lbl_principal_angle_->setStyleSheet("font-family: Consolas, monospace; font-weight: bold; color: #FBBF24; font-size: 11px;");

    lbl_start_tangent_ = new QLabel("0.00°", grp_path);
    lbl_start_tangent_->setStyleSheet("font-family: Consolas, monospace; color: #E2E8F0; font-size: 11px;");

    lbl_winding_dir_ = new QLabel("-", grp_path);
    lbl_winding_dir_->setStyleSheet("color: #E2E8F0; font-weight: 500; font-size: 11px;");

    lbl_total_points_ = new QLabel("0 điểm", grp_path);
    lbl_total_points_->setStyleSheet("font-family: Consolas, monospace; color: #E2E8F0; font-size: 11px;");

    auto make_metric_box = [](const QString& title, QWidget* val_widget) {
        auto* box = new QWidget();
        auto* lay = new QVBoxLayout(box);
        lay->setContentsMargins(4, 2, 4, 2);
        lay->setSpacing(1);
        auto* lbl_t = new QLabel(title, box);
        lbl_t->setStyleSheet("color: #94A3B8; font-size: 10px; font-weight: 500;");
        lay->addWidget(lbl_t);
        lay->addWidget(val_widget);
        box->setStyleSheet("background-color: #0B0F19; border: 1px solid #1E293B; border-radius: 4px;");
        return box;
    };

    grid_metrics->addWidget(make_metric_box("Tâm Quỹ Đạo (X, Y):", lbl_center_coords_), 0, 0);
    grid_metrics->addWidget(make_metric_box("Tổng Chiều Dài:", lbl_total_length_), 0, 1);
    grid_metrics->addWidget(make_metric_box("Hướng Chính (θ):", lbl_principal_angle_), 1, 0);
    grid_metrics->addWidget(make_metric_box("Tiếp Tuyến Đầu:", lbl_start_tangent_), 1, 1);
    grid_metrics->addWidget(make_metric_box("Kiểu / Chiều Kín:", lbl_winding_dir_), 2, 0);
    grid_metrics->addWidget(make_metric_box("Tổng Số Điểm:", lbl_total_points_), 2, 1);
    path_layout->addLayout(grid_metrics);

    auto* h_path_btns = new QHBoxLayout();
    h_path_btns->setSpacing(4);
    btn_select_all_ = new QPushButton("✅ Chọn Tất Cả", grp_path);
    btn_select_all_->setStyleSheet(
        "QPushButton { background-color: #065F46; border: 1px solid #059669; color: #ECFDF5; font-weight: bold; padding: 5px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background-color: #047857; border-color: #10B981; }"
    );

    btn_clear_all_ = new QPushButton("❌ Bỏ Chọn", grp_path);
    btn_clear_all_->setStyleSheet(
        "QPushButton { background-color: #1E293B; border: 1px solid #475569; color: #F1F5F9; padding: 5px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background-color: #334155; }"
    );

    btn_fit_view_ = new QPushButton("🔍 Zoom Vừa", grp_path);
    btn_fit_view_->setStyleSheet(
        "QPushButton { background-color: #1E293B; border: 1px solid #334155; color: #38BDF8; font-weight: 500; padding: 5px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background-color: #334155; }"
    );

    h_path_btns->addWidget(btn_select_all_);
    h_path_btns->addWidget(btn_clear_all_);
    h_path_btns->addWidget(btn_fit_view_);
    path_layout->addLayout(h_path_btns);
    lay_tab1->addWidget(grp_path);

    // Navigation CTA Button to Tab 2
    btn_next_to_export_ = new QPushButton("➡️ TIẾP THEO: XEM MẪU VISION & XUẤT FILE 📦", container_tab1);
    btn_next_to_export_->setStyleSheet(
        "QPushButton {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #0284C7, stop:1 #0369A1);"
        "  color: #FFFFFF;"
        "  font-weight: bold;"
        "  padding: 8px 12px;"
        "  border: 1px solid #38BDF8;"
        "  border-radius: 5px;"
        "  font-size: 11px;"
        "}"
        "QPushButton:hover { background-color: #0369A1; border-color: #7DD3FC; }"
    );
    lay_tab1->addWidget(btn_next_to_export_);

    tab1_scroll->setWidget(container_tab1);
    main_tabs_->addTab(tab1_scroll, "🎯 1. Mặt Keo & Quỹ Đạo");

    // ========================================================
    // TAB 2: 📦 MẪU VISION & XUẤT FILE (Template & Export Hub)
    // ========================================================
    auto* tab2_scroll = new QScrollArea(main_tabs_);
    tab2_scroll->setWidgetResizable(true);
    tab2_scroll->setFrameShape(QFrame::NoFrame);
    tab2_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* container_tab2 = new QWidget(tab2_scroll);
    auto* lay_tab2 = new QVBoxLayout(container_tab2);
    lay_tab2->setSpacing(10);
    lay_tab2->setContentsMargins(6, 6, 6, 6);

    // 1. Cấu Hình Mẫu Vision (Template Settings)
    auto* grp_template = new QGroupBox("⚙️ Cấu Hình Mẫu Vision (Template Trainer)", container_tab2);
    auto* template_layout = new QVBoxLayout(grp_template);
    template_layout->setSpacing(6);
    template_layout->setContentsMargins(8, 12, 8, 8);

    auto* grid_params = new QGridLayout();
    grid_params->setSpacing(4);

    spin_px_per_mm_ = new QDoubleSpinBox(grp_template);
    spin_px_per_mm_->setRange(0.5, 50.0);
    spin_px_per_mm_->setValue(5.0);
    spin_px_per_mm_->setSuffix(" px/mm");

    spin_padding_px_ = new QSpinBox(grp_template);
    spin_padding_px_->setRange(0, 200);
    spin_padding_px_->setValue(40);
    spin_padding_px_->setSuffix(" px");

    spin_line_thick_ = new QSpinBox(grp_template);
    spin_line_thick_->setRange(1, 10);
    spin_line_thick_->setValue(1);
    spin_line_thick_->setSuffix(" px (Canny)");
    spin_line_thick_->setToolTip("Độ dày nét template. Mặc định 1 px (chuẩn nét Canny skeleton mảnh cho Halcon Shape-Based Matching).");

    spin_pyramid_levels_ = new QSpinBox(grp_template);
    spin_pyramid_levels_->setRange(1, 5);
    spin_pyramid_levels_->setValue(3);
    spin_pyramid_levels_->setSuffix(" cấp");

    grid_params->addWidget(new QLabel("Độ phân giải:", grp_template), 0, 0);
    grid_params->addWidget(spin_px_per_mm_, 0, 1);
    grid_params->addWidget(new QLabel("Khoảng đệm:", grp_template), 0, 2);
    grid_params->addWidget(spin_padding_px_, 0, 3);

    grid_params->addWidget(new QLabel("Độ dày nét:", grp_template), 1, 0);
    grid_params->addWidget(spin_line_thick_, 1, 1);
    grid_params->addWidget(new QLabel("Tầng Pyramid:", grp_template), 1, 2);
    grid_params->addWidget(spin_pyramid_levels_, 1, 3);
    template_layout->addLayout(grid_params);

    lbl_template_dims_ = new QLabel("Chưa tạo template", grp_template);
    lbl_template_dims_->setStyleSheet("font-family: Consolas, monospace; color: #38BDF8; font-weight: bold; font-size: 11px;");

    lbl_template_bounds_ = new QLabel("-", grp_template);
    lbl_template_bounds_->setStyleSheet("font-family: Consolas, monospace; color: #94A3B8; font-size: 10px;");

    auto* form_tpl_stats = new QFormLayout();
    form_tpl_stats->setSpacing(3);
    form_tpl_stats->addRow("Kích thước ảnh:", lbl_template_dims_);
    form_tpl_stats->addRow("Vùng CAD (Bounds):", lbl_template_bounds_);
    template_layout->addLayout(form_tpl_stats);
    lay_tab2->addWidget(grp_template);

    // 2. Ảnh Mẫu Vision Trực Quan (Live Preview)
    auto* grp_preview = new QGroupBox("🖼️ Ảnh Mẫu Vision (Halcon Edge Model)", container_tab2);
    auto* prev_layout = new QVBoxLayout(grp_preview);
    prev_layout->setSpacing(4);
    prev_layout->setContentsMargins(8, 12, 8, 8);

    lbl_template_img_preview_ = new QLabel(grp_preview);
    lbl_template_img_preview_->setAlignment(Qt::AlignCenter);
    lbl_template_img_preview_->setStyleSheet(
        "background-color: #070A11; border: 1px solid #1E293B; border-radius: 6px; min-height: 160px; color: #64748B;"
    );
    lbl_template_img_preview_->setText("Chưa có ảnh mẫu template (Halcon Edge Model)");
    prev_layout->addWidget(lbl_template_img_preview_);
    lay_tab2->addWidget(grp_preview);

    // 3. Xuất Dữ Liệu Cho Vision Matching (Export Hub)
    auto* grp_export = new QGroupBox("📦 Xuất Dữ Liệu Cho Vision Matching (Export Hub)", container_tab2);
    auto* export_layout = new QVBoxLayout(grp_export);
    export_layout->setSpacing(6);
    export_layout->setContentsMargins(8, 12, 8, 8);

    btn_export_package_ = new QPushButton("📦 XUẤT TRỌN GÓI CHO VISION MATCHING\n(Đầy đủ 5 file cho Halcon & Robot keo)", grp_export);
    btn_export_package_->setStyleSheet(
        "QPushButton {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #10B981, stop:1 #059669);"
        "  color: #FFFFFF;"
        "  font-weight: bold;"
        "  padding: 8px;"
        "  border: 1px solid #34D399;"
        "  border-radius: 5px;"
        "  font-size: 11px;"
        "}"
        "QPushButton:hover {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #34D399, stop:1 #10B981);"
        "  border-color: #6EE7B7;"
        "}"
        "QPushButton:pressed { background: #047857; }"
    );
    export_layout->addWidget(btn_export_package_);

    auto* grid_sub_exports = new QGridLayout();
    grid_sub_exports->setSpacing(4);
    btn_export_path_json_ = new QPushButton("💾 Quỹ Đạo JSON", grp_export);
    btn_export_path_csv_ = new QPushButton("📊 Bảng CSV", grp_export);
    btn_export_template_png_ = new QPushButton("🖼️ Ảnh Mẫu PNG", grp_export);
    btn_export_dxf_ = new QPushButton("📐 File DXF (XLD)", grp_export);
    btn_export_template_json_ = new QPushButton("📄 Features JSON", grp_export);

    for (auto* b : {btn_export_path_json_, btn_export_path_csv_, btn_export_template_png_, btn_export_template_json_}) {
        b->setStyleSheet(
            "QPushButton { background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 5px; font-weight: 500; font-size: 11px; color: #E2E8F0; }"
            "QPushButton:hover { background-color: #334155; border-color: #38BDF8; color: white; }"
            "QPushButton:pressed { background-color: #0369A1; }"
        );
    }
    btn_export_dxf_->setStyleSheet(
        "QPushButton { background-color: #0F172A; border: 1px solid #0EA5E9; border-radius: 4px; padding: 5px; font-weight: bold; font-size: 11px; color: #38BDF8; }"
        "QPushButton:hover { background-color: #0369A1; border-color: #7DD3FC; color: white; }"
        "QPushButton:pressed { background-color: #0284C7; }"
    );

    grid_sub_exports->addWidget(btn_export_path_json_, 0, 0);
    grid_sub_exports->addWidget(btn_export_path_csv_, 0, 1);
    grid_sub_exports->addWidget(btn_export_template_png_, 1, 0);
    grid_sub_exports->addWidget(btn_export_dxf_, 1, 1);
    grid_sub_exports->addWidget(btn_export_template_json_, 2, 0, 1, 2);
    export_layout->addLayout(grid_sub_exports);
    lay_tab2->addWidget(grp_export);

    // 4. Live Inspector
    tab_previews_ = new QTabWidget(container_tab2);
    tab_previews_->setMaximumHeight(180);

    // Tab 1: Path JSON
    auto* t1_w = new QWidget();
    auto* t1_l = new QVBoxLayout(t1_w);
    t1_l->setContentsMargins(4, 4, 4, 4);
    t1_l->setSpacing(2);
    auto* h_t1_top = new QHBoxLayout();
    btn_copy_json_ = new QPushButton("📋 Copy", t1_w);
    btn_copy_json_->setStyleSheet("padding: 2px 6px; font-size: 10px; background-color: #1E293B; border: 1px solid #334155;");
    h_t1_top->addStretch(1);
    h_t1_top->addWidget(btn_copy_json_);
    t1_l->addLayout(h_t1_top);
    text_path_json_ = new QTextEdit(t1_w);
    text_path_json_->setReadOnly(true);
    text_path_json_->setFont(QFont("Consolas", 8));
    text_path_json_->setStyleSheet("background-color: #070A11; color: #38BDF8; border: 1px solid #1E293B; border-radius: 4px;");
    t1_l->addWidget(text_path_json_);
    tab_previews_->addTab(t1_w, "📄 JSON");

    // Tab 2: CSV
    auto* t2_w = new QWidget();
    auto* t2_l = new QVBoxLayout(t2_w);
    t2_l->setContentsMargins(4, 4, 4, 4);
    t2_l->setSpacing(2);
    auto* h_t2_top = new QHBoxLayout();
    btn_copy_csv_ = new QPushButton("📋 Copy", t2_w);
    btn_copy_csv_->setStyleSheet("padding: 2px 6px; font-size: 10px; background-color: #1E293B; border: 1px solid #334155;");
    h_t2_top->addStretch(1);
    h_t2_top->addWidget(btn_copy_csv_);
    t2_l->addLayout(h_t2_top);
    text_path_csv_ = new QTextEdit(t2_w);
    text_path_csv_->setReadOnly(true);
    text_path_csv_->setFont(QFont("Consolas", 8));
    text_path_csv_->setStyleSheet("background-color: #070A11; color: #34D399; border: 1px solid #1E293B; border-radius: 4px;");
    t2_l->addWidget(text_path_csv_);
    tab_previews_->addTab(t2_w, "📊 CSV");

    // Tab 3: Features
    auto* t3_w = new QWidget();
    auto* t3_l = new QVBoxLayout(t3_w);
    t3_l->setContentsMargins(4, 4, 4, 4);
    t3_l->setSpacing(2);
    auto* h_t3_top = new QHBoxLayout();
    btn_copy_template_ = new QPushButton("📋 Copy", t3_w);
    btn_copy_template_->setStyleSheet("padding: 2px 6px; font-size: 10px; background-color: #1E293B; border: 1px solid #334155;");
    h_t3_top->addStretch(1);
    h_t3_top->addWidget(btn_copy_template_);
    t3_l->addLayout(h_t3_top);
    text_template_json_ = new QTextEdit(t3_w);
    text_template_json_->setReadOnly(true);
    text_template_json_->setFont(QFont("Consolas", 8));
    text_template_json_->setStyleSheet("background-color: #070A11; color: #FBBF24; border: 1px solid #1E293B; border-radius: 4px;");
    t3_l->addWidget(text_template_json_);
    tab_previews_->addTab(t3_w, "🖼️ Features");

    // Tab 4: Halcon XLD Script
    auto* t4_w = new QWidget();
    auto* t4_l = new QVBoxLayout(t4_w);
    t4_l->setContentsMargins(4, 4, 4, 4);
    t4_l->setSpacing(2);
    auto* h_t4_top = new QHBoxLayout();
    btn_copy_halcon_ = new QPushButton("📋 Copy Halcon Script", t4_w);
    btn_copy_halcon_->setStyleSheet("padding: 2px 6px; font-size: 10px; background-color: #0F172A; border: 1px solid #0EA5E9; color: #38BDF8; font-weight: bold;");
    h_t4_top->addStretch(1);
    h_t4_top->addWidget(btn_copy_halcon_);
    t4_l->addLayout(h_t4_top);
    text_halcon_code_ = new QTextEdit(t4_w);
    text_halcon_code_->setReadOnly(true);
    text_halcon_code_->setFont(QFont("Consolas", 8));
    text_halcon_code_->setStyleSheet("background-color: #070A11; color: #A7F3D0; border: 1px solid #1E293B; border-radius: 4px;");
    t4_l->addWidget(text_halcon_code_);
    tab_previews_->addTab(t4_w, "📐 Halcon XLD");

    lay_tab2->addWidget(tab_previews_);

    // Back to Path CTA Button
    btn_back_to_path_ = new QPushButton("⬅️ QUAY LẠI CHỌN MẶT & ĐƯỜNG KEO", container_tab2);
    btn_back_to_path_->setStyleSheet(
        "QPushButton { background-color: #1E293B; border: 1px solid #475569; color: #E2E8F0; font-weight: 500; padding: 6px; border-radius: 4px; font-size: 11px; }"
        "QPushButton:hover { background-color: #334155; border-color: #38BDF8; color: white; }"
    );
    lay_tab2->addWidget(btn_back_to_path_);

    tab2_scroll->setWidget(container_tab2);
    main_tabs_->addTab(tab2_scroll, "📦 2. Mẫu Vision & Xuất File");

    outer_layout->addWidget(main_tabs_);

    // ==========================================
    // Event Connections
    // ==========================================
    connect(btn_open_step_, &QPushButton::clicked, this, &SidebarPanel::openStepRequested);
    connect(btn_select_all_, &QPushButton::clicked, this, &SidebarPanel::selectAllSketchRequested);
    connect(btn_clear_all_, &QPushButton::clicked, this, &SidebarPanel::clearSelectionRequested);
    connect(btn_fit_view_, &QPushButton::clicked, this, &SidebarPanel::fitViewRequested);

    connect(btn_next_to_export_, &QPushButton::clicked, this, [this]() {
        main_tabs_->setCurrentIndex(1);
    });
    connect(btn_back_to_path_, &QPushButton::clicked, this, [this]() {
        main_tabs_->setCurrentIndex(0);
    });

    // Segmented View Buttons
    connect(btn_view_top_, &QPushButton::clicked, this, [this]() { onDropdownViewChanged(0); });
    connect(btn_view_bottom_, &QPushButton::clicked, this, [this]() { onDropdownViewChanged(1); });
    connect(btn_view_front_, &QPushButton::clicked, this, [this]() { onDropdownViewChanged(2); });
    connect(btn_view_back_, &QPushButton::clicked, this, [this]() { onDropdownViewChanged(3); });
    connect(btn_view_left_, &QPushButton::clicked, this, [this]() { onDropdownViewChanged(4); });
    connect(btn_view_right_, &QPushButton::clicked, this, [this]() { onDropdownViewChanged(5); });
    connect(btn_view_iso_, &QPushButton::clicked, this, [this]() {
        emit homeViewRequested();
        highlight_active_view_button(6);
    });

    connect(combo_views_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SidebarPanel::onDropdownViewChanged);

    connect(btn_export_package_, &QPushButton::clicked, this, &SidebarPanel::exportPackageRequested);
    connect(btn_export_path_json_, &QPushButton::clicked, this, &SidebarPanel::exportPathJsonRequested);
    connect(btn_export_path_csv_, &QPushButton::clicked, this, &SidebarPanel::exportPathCsvRequested);
    connect(btn_export_template_png_, &QPushButton::clicked, this, &SidebarPanel::exportTemplatePngRequested);
    connect(btn_export_template_json_, &QPushButton::clicked, this, &SidebarPanel::exportTemplateJsonRequested);
    connect(btn_export_dxf_, &QPushButton::clicked, this, &SidebarPanel::exportDxfRequested);

    // Dynamic template regeneration on parameter change
    connect(spin_px_per_mm_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() {
        emit templateConfigChanged();
    });
    connect(spin_padding_px_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
        emit templateConfigChanged();
    });
    connect(spin_line_thick_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
        emit templateConfigChanged();
    });
    connect(spin_pyramid_levels_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
        emit templateConfigChanged();
    });

    // Copy to clipboard handlers
    connect(btn_copy_json_, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(text_path_json_->toPlainText());
    });
    connect(btn_copy_csv_, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(text_path_csv_->toPlainText());
    });
    connect(btn_copy_template_, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(text_template_json_->toPlainText());
    });
    connect(btn_copy_halcon_, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(text_halcon_code_->toPlainText());
    });

    highlight_active_view_button(0);
}

void SidebarPanel::highlight_active_view_button(int index) {
    for (size_t i = 0; i < view_buttons_.size(); ++i) {
        if (static_cast<int>(i) == index) {
            view_buttons_[i]->setStyleSheet(
                "QPushButton {"
                "  background-color: #0369A1;"
                "  border: 1px solid #38BDF8;"
                "  border-radius: 4px;"
                "  padding: 6px 4px;"
                "  font-weight: bold;"
                "  font-size: 11px;"
                "  text-align: center;"
                "  color: #FFFFFF;"
                "}"
            );
        } else {
            view_buttons_[i]->setStyleSheet(
                "QPushButton {"
                "  background-color: #1E293B;"
                "  border: 1px solid #334155;"
                "  border-radius: 4px;"
                "  padding: 6px 4px;"
                "  font-weight: 500;"
                "  font-size: 11px;"
                "  text-align: center;"
                "  color: #E2E8F0;"
                "}"
                "QPushButton:hover {"
                "  background-color: #334155;"
                "  border-color: #38BDF8;"
                "  color: #FFFFFF;"
                "}"
                "QPushButton:pressed {"
                "  background-color: #0369A1;"
                "}"
            );
        }
    }
}

void SidebarPanel::onDropdownViewChanged(int index) {
    if (index >= 0 && index < 6) {
        highlight_active_view_button(index);
        emit viewSelected(static_cast<StdView>(index));
    } else if (index == 6) {
        highlight_active_view_button(6);
        emit homeViewRequested();
    }
}

void SidebarPanel::set_model_info(const StepModelInfo& info) {
    edit_step_path_->setText(QString::fromStdString(info.filepath));
    lbl_solids_->setText(QString("%1 Khối").arg(info.solid_count));
    lbl_sketch_curves_->setText(QString("🟢 %1 đường 2D sketch (Dùng làm keo)").arg(info.unbodied_curve_count));
    lbl_body_edges_->setText(QString("⚪ %1 nét body (Chỉ tham chiếu)").arg(info.body_edge_count));

    QString bbox = QString("[%1, %2, %3] ➔ [%4, %5, %6] mm")
        .arg(info.bbox_min.x, 0, 'f', 1)
        .arg(info.bbox_min.y, 0, 'f', 1)
        .arg(info.bbox_min.z, 0, 'f', 1)
        .arg(info.bbox_max.x, 0, 'f', 1)
        .arg(info.bbox_max.y, 0, 'f', 1)
        .arg(info.bbox_max.z, 0, 'f', 1);
    lbl_bbox_->setText(bbox);
}

void SidebarPanel::set_active_view(StdView view, double depth_mm) {
    int idx = static_cast<int>(view);
    if (combo_views_->currentIndex() != idx) {
        combo_views_->blockSignals(true);
        combo_views_->setCurrentIndex(idx);
        combo_views_->blockSignals(false);
    }
    highlight_active_view_button(idx);

    const WorkingFace frame = std_view_frame(view);
    lbl_plane_normal_->setText(QString("[%1, %2, %3]")
        .arg(frame.normal.x, 0, 'f', 3)
        .arg(frame.normal.y, 0, 'f', 3)
        .arg(frame.normal.z, 0, 'f', 3));
    lbl_plane_depth_->setText(QString("%1 mm").arg(depth_mm, 0, 'f', 3));
}

void SidebarPanel::set_glue_path_set(const GluePathSet& path_set) {
    current_path_set_ = path_set;

    if (path_set.paths.empty()) {
        lbl_selected_paths_->setText("● Chưa chọn nét keo nào (0 paths)");
        lbl_selected_paths_->setStyleSheet(
            "background-color: #451A03; border: 1px solid #B45309; border-radius: 5px; padding: 5px 10px; color: #FBBF24; font-weight: bold; font-size: 12px;"
        );
        lbl_center_coords_->setText("(0.000, 0.000)");
        lbl_principal_angle_->setText("-");
        lbl_start_tangent_->setText("-");
        lbl_winding_dir_->setText("-");
        lbl_total_length_->setText("0.000 mm");
        lbl_total_points_->setText("0 pts");
        text_path_json_->clear();
        text_path_csv_->clear();
        return;
    }

    lbl_selected_paths_->setText(QString("● Đã chọn %1 đường keo 2D sketch").arg(path_set.paths.size()));
    lbl_selected_paths_->setStyleSheet(
        "background-color: #064E3B; border: 1px solid #059669; border-radius: 5px; padding: 5px 10px; color: #34D399; font-weight: bold; font-size: 12px;"
    );

    double tot_len = 0.0;
    size_t tot_pts = 0;
    double weighted_cx = 0.0;
    double weighted_cy = 0.0;

    for (const auto& p : path_set.paths) {
        tot_len += p.length_mm;
        tot_pts += p.points.size();
        weighted_cx += p.center.x * p.length_mm;
        weighted_cy += p.center.y * p.length_mm;
    }

    Point2D overall_center = path_set.paths.front().center;
    if (tot_len > 1e-9) {
        overall_center = {weighted_cx / tot_len, weighted_cy / tot_len};
    }

    if (path_set.paths.size() == 1) {
        const auto& p = path_set.paths.front();
        lbl_center_coords_->setText(QString("(%1, %2)").arg(p.center.x, 0, 'f', 2).arg(p.center.y, 0, 'f', 2));
        lbl_principal_angle_->setText(QString("%1°").arg(p.angle_deg, 0, 'f', 2));
        lbl_start_tangent_->setText(QString("%1°").arg(p.start_tangent_deg, 0, 'f', 2));
        lbl_winding_dir_->setText(QString::fromLatin1(winding_to_string(p.winding)));
    } else {
        lbl_center_coords_->setText(QString("(%1, %2)").arg(overall_center.x, 0, 'f', 2).arg(overall_center.y, 0, 'f', 2));
        lbl_principal_angle_->setText(QString("%1° (P1)").arg(path_set.paths.front().angle_deg, 0, 'f', 2));
        lbl_start_tangent_->setText(QString("%1° (P1)").arg(path_set.paths.front().start_tangent_deg, 0, 'f', 2));
        lbl_winding_dir_->setText(QString("%1 paths").arg(path_set.paths.size()));
    }

    lbl_total_length_->setText(QString("%1 mm").arg(tot_len, 0, 'f', 2));
    lbl_total_points_->setText(QString("%1 pts").arg(tot_pts));

    text_path_json_->setPlainText(QString::fromStdString(path_set.to_json().dump(2)));
    text_path_csv_->setPlainText(QString::fromStdString(path_set.to_csv()));
}

void SidebarPanel::set_template_preview(const VisionTemplate& tpl) {
    current_template_ = tpl;

    if (tpl.width > 0 && tpl.height > 0) {
        lbl_template_dims_->setText(QString("%1 × %2 px | %3 features")
            .arg(tpl.width)
            .arg(tpl.height)
            .arg(tpl.levels.empty() ? 0 : tpl.levels.front().features.size()));

        lbl_template_bounds_->setText(QString("[%1, %2] × [%3, %4] mm")
            .arg(tpl.cad_min_x, 0, 'f', 1)
            .arg(tpl.cad_max_x, 0, 'f', 1)
            .arg(tpl.cad_min_y, 0, 'f', 1)
            .arg(tpl.cad_max_y, 0, 'f', 1));

        const cv::Mat& show_img = !tpl.preview_image.empty() ? tpl.preview_image : tpl.model_image;
        if (!show_img.empty()) {
            QImage qimg;
            if (show_img.channels() == 3) {
                qimg = QImage(show_img.data, show_img.cols, show_img.rows,
                              static_cast<int>(show_img.step), QImage::Format_BGR888).copy();
            } else {
                qimg = QImage(show_img.data, show_img.cols, show_img.rows,
                              static_cast<int>(show_img.step), QImage::Format_Grayscale8).copy();
            }
            lbl_template_img_preview_->setPixmap(
                QPixmap::fromImage(qimg).scaled(340, 180, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }

        text_path_json_->setPlainText(QString::fromStdString(current_path_set_.to_json(&tpl).dump(2)));
        text_path_csv_->setPlainText(QString::fromStdString(current_path_set_.to_csv(&tpl)));
        text_template_json_->setPlainText(QString::fromStdString(tpl.to_json().dump(2)));
        std::string halcon_code = DxfExporter::generate_halcon_hdev_script(job_name(), job_name() + "_template_model.dxf", tpl.pixels_per_mm);
        text_halcon_code_->setPlainText(QString::fromStdString(halcon_code));
    } else {
        lbl_template_dims_->setText("Chưa tạo template");
        lbl_template_bounds_->setText("-");
        lbl_template_img_preview_->clear();
        lbl_template_img_preview_->setText("Chưa có ảnh mẫu template (Halcon Edge Model)");
        text_halcon_code_->clear();
    }
}

std::string SidebarPanel::job_name() const {
    return edit_job_name_->text().toStdString();
}

VisionConfig SidebarPanel::vision_config() const {
    VisionConfig cfg;
    cfg.pixels_per_mm = spin_px_per_mm_->value();
    cfg.padding_px = spin_padding_px_->value();
    cfg.line_thickness_px = spin_line_thick_->value();
    cfg.pyramid_levels = spin_pyramid_levels_->value();
    cfg.gaussian_sigma = 0.0;
    cfg.canny_skeleton_1px = (cfg.line_thickness_px == 1);
    return cfg;
}

} // namespace glue
