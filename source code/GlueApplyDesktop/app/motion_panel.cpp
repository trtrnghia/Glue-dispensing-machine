#include "motion_panel.hpp"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QApplication>
#include <QClipboard>

namespace glue {

MotionPanel::MotionPanel(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void MotionPanel::setup_ui() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setSpacing(8);
    main_layout->setContentsMargins(8, 8, 8, 8);

    // 1. Projection Plane Info
    auto* grp_plane = new QGroupBox("📐 Mặt Phẳng Chiếu (Dispensing Plane)", this);
    auto* form_plane = new QFormLayout(grp_plane);
    form_plane->setSpacing(5);

    lbl_view_name_ = new QLabel("Chiếu Bằng (Top)", this);
    lbl_view_name_->setStyleSheet("font-weight: bold; color: #58a6ff; font-size: 12px;");
    lbl_normal_vec_ = new QLabel("(0.000, 0.000, 1.000)", this);
    lbl_axes_local_ = new QLabel("X: (1, 0, 0) | Y: (0, 1, 0)", this);

    form_plane->addRow("Mặt chiếu:", lbl_view_name_);
    form_plane->addRow("Pháp tuyến (Normal):", lbl_normal_vec_);
    form_plane->addRow("Hệ trục cục bộ:", lbl_axes_local_);
    main_layout->addWidget(grp_plane);

    // 2. Path Center (Tâm của đường path)
    auto* grp_center = new QGroupBox("🎯 Tọa Độ Tâm (Path Center)", this);
    auto* form_center = new QFormLayout(grp_center);
    form_center->setSpacing(5);

    lbl_center_coords_ = new QLabel("Chưa chọn path", this);
    lbl_center_coords_->setStyleSheet("font-weight: bold; color: #3fb950; font-size: 13px;");
    lbl_depth_coord_ = new QLabel("0.000 mm", this);

    form_center->addRow("Tâm cục bộ (X, Y):", lbl_center_coords_);
    form_center->addRow("Độ sâu mặt phẳng:", lbl_depth_coord_);
    main_layout->addWidget(grp_center);

    // 3. Path Direction & Orientation (Hướng quay & Chiều đi keo)
    auto* grp_dir = new QGroupBox("🔄 Hướng Quay & Chiều Keo (Direction)", this);
    auto* form_dir = new QFormLayout(grp_dir);
    form_dir->setSpacing(5);

    lbl_principal_angle_ = new QLabel("0.000°", this);
    lbl_principal_angle_->setStyleSheet("font-weight: bold; color: #e3b341; font-size: 12px;");
    lbl_start_tangent_ = new QLabel("0.000°", this);
    lbl_winding_dir_ = new QLabel("Open", this);
    lbl_winding_dir_->setStyleSheet("font-weight: bold; color: #58a6ff;");

    form_dir->addRow("Góc hướng chính (θ):", lbl_principal_angle_);
    form_dir->addRow("Góc tiếp tuyến đầu:", lbl_start_tangent_);
    form_dir->addRow("Chiều đường kín (Winding):", lbl_winding_dir_);
    main_layout->addWidget(grp_dir);

    // 4. Paths Summary
    auto* grp_summary = new QGroupBox("📍 Thông Số Chi Tiết Đường Path", this);
    auto* form_summary = new QFormLayout(grp_summary);
    form_summary->setSpacing(5);

    lbl_total_paths_ = new QLabel("0 đường", this);
    lbl_total_length_ = new QLabel("0.000 mm", this);
    lbl_total_points_ = new QLabel("0 điểm", this);

    form_summary->addRow("Số đường keo chọn:", lbl_total_paths_);
    form_summary->addRow("Tổng chiều dài rải:", lbl_total_length_);
    form_summary->addRow("Tổng số điểm mẫu:", lbl_total_points_);
    main_layout->addWidget(grp_summary);

    // 5. Output Preview Tabs (JSON & CSV)
    tab_previews_ = new QTabWidget(this);
    
    text_json_preview_ = new QTextEdit(this);
    text_json_preview_->setReadOnly(true);
    text_json_preview_->setFont(QFont("Consolas", 9));
    text_json_preview_->setPlaceholderText("Dữ liệu JSON (tâm, hướng, các điểm) sẽ xuất hiện ở đây...");
    tab_previews_->addTab(text_json_preview_, "📄 JSON Preview");

    text_csv_preview_ = new QTextEdit(this);
    text_csv_preview_->setReadOnly(true);
    text_csv_preview_->setFont(QFont("Consolas", 9));
    text_csv_preview_->setPlaceholderText("Dữ liệu CSV tọa độ sẽ xuất hiện ở đây...");
    tab_previews_->addTab(text_csv_preview_, "📊 CSV Preview");

    main_layout->addWidget(tab_previews_);

    // 6. Action Buttons (Export & Copy)
    btn_export_json_ = new QPushButton("💾 Xuất File JSON (Tâm, Hướng, Điểm)...", this);
    btn_export_json_->setStyleSheet("background-color: #238636; color: white; font-weight: bold; padding: 8px; border-radius: 4px; font-size: 12px;");
    main_layout->addWidget(btn_export_json_);

    auto* h_btns = new QHBoxLayout();
    btn_export_csv_ = new QPushButton("📊 Xuất CSV", this);
    btn_export_txt_ = new QPushButton("📄 Xuất TXT", this);
    btn_copy_clipboard_ = new QPushButton("📋 Sao chép", this);
    h_btns->addWidget(btn_export_csv_);
    h_btns->addWidget(btn_export_txt_);
    h_btns->addWidget(btn_copy_clipboard_);
    main_layout->addLayout(h_btns);

    connect(btn_export_json_, &QPushButton::clicked, this, &MotionPanel::exportJsonRequested);
    connect(btn_export_csv_, &QPushButton::clicked, this, &MotionPanel::exportCsvRequested);
    connect(btn_export_txt_, &QPushButton::clicked, this, &MotionPanel::exportTxtRequested);
    connect(btn_copy_clipboard_, &QPushButton::clicked, this, [this]() {
        QString text = tab_previews_->currentIndex() == 0 
            ? text_json_preview_->toPlainText() 
            : text_csv_preview_->toPlainText();
        if (!text.isEmpty()) {
            QApplication::clipboard()->setText(text);
            emit copyToClipboardRequested();
        }
    });
}

void MotionPanel::set_glue_path_set(const GluePathSet& path_set) {
    current_path_set_ = path_set;

    // 1. Plane Info
    lbl_view_name_->setText(QString("%1 (%2)")
        .arg(QString::fromUtf8(std_view_name_vi(path_set.view)))
        .arg(std_view_name_en(path_set.view)));

    const WorkingFace frame = std_view_frame(path_set.view);
    lbl_normal_vec_->setText(QString("(%1, %2, %3)")
        .arg(frame.normal.x, 0, 'f', 3)
        .arg(frame.normal.y, 0, 'f', 3)
        .arg(frame.normal.z, 0, 'f', 3));

    lbl_axes_local_->setText(QString("X: (%1, %2, %3) | Y: (%4, %5, %6)")
        .arg(frame.axis_x.x, 0, 'f', 2).arg(frame.axis_x.y, 0, 'f', 2).arg(frame.axis_x.z, 0, 'f', 2)
        .arg(frame.axis_y.x, 0, 'f', 2).arg(frame.axis_y.y, 0, 'f', 2).arg(frame.axis_y.z, 0, 'f', 2));

    lbl_depth_coord_->setText(QString("%1 mm").arg(path_set.depth_mm, 0, 'f', 3));

    // If no paths selected
    if (path_set.paths.empty()) {
        lbl_center_coords_->setText("Chưa chọn path nào");
        lbl_principal_angle_->setText("-");
        lbl_start_tangent_->setText("-");
        lbl_winding_dir_->setText("-");
        lbl_total_paths_->setText("0 đường");
        lbl_total_length_->setText("0.000 mm");
        lbl_total_points_->setText("0 điểm");
        text_json_preview_->setPlainText(QString::fromStdString(path_set.to_json().dump(2)));
        text_csv_preview_->setPlainText(QString::fromStdString(path_set.to_csv()));
        return;
    }

    // Multiple paths or single path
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
        lbl_center_coords_->setText(QString("(%1, %2) mm")
            .arg(p.center.x, 0, 'f', 3)
            .arg(p.center.y, 0, 'f', 3));
        lbl_principal_angle_->setText(QString("%1°").arg(p.angle_deg, 0, 'f', 2));
        lbl_start_tangent_->setText(QString("%1°").arg(p.start_tangent_deg, 0, 'f', 2));
        lbl_winding_dir_->setText(QString::fromLatin1(winding_to_string(p.winding)));
    } else {
        lbl_center_coords_->setText(QString("Chung: (%1, %2) mm")
            .arg(overall_center.x, 0, 'f', 3)
            .arg(overall_center.y, 0, 'f', 3));
        lbl_principal_angle_->setText(QString("%1° (Path 1)").arg(path_set.paths.front().angle_deg, 0, 'f', 2));
        lbl_start_tangent_->setText(QString("%1° (Path 1)").arg(path_set.paths.front().start_tangent_deg, 0, 'f', 2));
        lbl_winding_dir_->setText(QString("%1 paths").arg(path_set.paths.size()));
    }

    lbl_total_paths_->setText(QString("%1 đường").arg(path_set.paths.size()));
    lbl_total_length_->setText(QString("%1 mm").arg(tot_len, 0, 'f', 3));
    lbl_total_points_->setText(QString("%1 điểm").arg(tot_pts));

    text_json_preview_->setPlainText(QString::fromStdString(path_set.to_json().dump(2)));
    text_csv_preview_->setPlainText(QString::fromStdString(path_set.to_csv()));
}

void MotionPanel::set_trajectory_output(const TrajectoryOutput& output) {
    GluePathSet ps;
    ps.depth_mm = output.center.z;
    ps.source_file = output.job_name;

    for (const auto& p : output.paths) {
        GluePath gp;
        gp.id = p.id;
        gp.points = p.points_local;
        gp.closed = (!p.points_local.empty() && 
                     p.points_local.front().approx_equals(p.points_local.back(), 1e-4));
        gp.compute_metrics();
        ps.paths.push_back(gp);
    }
    set_glue_path_set(ps);
}

} // namespace glue
