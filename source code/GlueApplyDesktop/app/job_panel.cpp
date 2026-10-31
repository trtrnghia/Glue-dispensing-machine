#include "job_panel.hpp"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QGridLayout>

namespace glue {

JobPanel::JobPanel(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void JobPanel::setup_ui() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setSpacing(8);
    main_layout->setContentsMargins(8, 8, 8, 8);

    // 1. Part & Job Setup
    auto* grp_job = new QGroupBox("⚙️ Thiết lập Dự án (Job Setup)", this);
    auto* form_job = new QFormLayout(grp_job);
    form_job->setSpacing(6);
    edit_job_name_ = new QLineEdit("glue_dispense_job", this);
    edit_step_path_ = new QLineEdit(this);
    edit_step_path_->setReadOnly(true);
    btn_open_step_ = new QPushButton("Browse STEP...", this);

    auto* step_h_layout = new QHBoxLayout();
    step_h_layout->addWidget(edit_step_path_);
    step_h_layout->addWidget(btn_open_step_);

    form_job->addRow("Tên Job:", edit_job_name_);
    form_job->addRow("File CAD:", step_h_layout);
    main_layout->addWidget(grp_job);

    // 2. CAD Model Summary (Solid vs 2D Sketch)
    auto* grp_cad = new QGroupBox("📦 Thông tin Mô hình (CAD Browser)", this);
    auto* form_cad = new QFormLayout(grp_cad);
    form_cad->setSpacing(5);
    lbl_solids_ = new QLabel("-", this);
    lbl_sketch_curves_ = new QLabel("0 (Có thể chọn làm keo)", this);
    lbl_sketch_curves_->setStyleSheet("font-weight: bold; color: #3fb950;");
    lbl_body_edges_ = new QLabel("0 (Chỉ tham chiếu, không thể chọn)", this);
    lbl_body_edges_->setStyleSheet("color: #8b949e;");
    lbl_bbox_ = new QLabel("-", this);

    form_cad->addRow("Khối Solid Bodies:", lbl_solids_);
    form_cad->addRow("Nét 2D Sketch:", lbl_sketch_curves_);
    form_cad->addRow("Nét trên Solid Body:", lbl_body_edges_);
    form_cad->addRow("Kích thước Bounding:", lbl_bbox_);
    main_layout->addWidget(grp_cad);

    // 3. Glue Dispensing Plane (6 Orthographic Technical Views)
    auto* grp_views = new QGroupBox("🎯 Mặt Bơm Keo (6 Mặt Chiếu Kỹ Thuật)", this);
    auto* view_vbox = new QVBoxLayout(grp_views);
    view_vbox->setSpacing(6);

    auto* grid_views = new QGridLayout();
    grid_views->setSpacing(4);

    view_btn_group_ = new QButtonGroup(this);
    view_btn_group_->setExclusive(true);

    const struct {
        StdView v;
        const char* label;
        int row;
        int col;
    } kButtons[] = {
        {StdView::Top,    "⬇️ Chiếu Bằng (Top)",   0, 0},
        {StdView::Bottom, "⬆️ Chiếu Đáy (Bot)",   0, 1},
        {StdView::Front,  "➡️ Chiếu Đứng (Front)", 1, 0},
        {StdView::Back,   "⬅️ Chiếu Sau (Back)",   1, 1},
        {StdView::Left,   "👈 Cạnh Trái (Left)",   2, 0},
        {StdView::Right,  "👉 Cạnh Phải (Right)",  2, 1},
    };

    QString btn_style = 
        "QToolButton { background-color: #23272e; border: 1px solid #388bfd; border-radius: 4px; padding: 6px; font-weight: bold; color: #58a6ff; }"
        "QToolButton:hover { background-color: #007acc; color: white; border-color: #79c0ff; }"
        "QToolButton:checked { background-color: #1f6feb; color: white; border: 2px solid #58a6ff; }";

    for (const auto& item : kButtons) {
        auto* btn = new QToolButton(grp_views);
        btn->setText(item.label);
        btn->setCheckable(true);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        btn->setStyleSheet(btn_style);
        view_btn_group_->addButton(btn, static_cast<int>(item.v));
        grid_views->addWidget(btn, item.row, item.col);
        view_btns_[static_cast<int>(item.v)] = btn;
    }
    view_vbox->addLayout(grid_views);

    // View info display
    auto* form_view_info = new QFormLayout();
    form_view_info->setSpacing(4);
    lbl_current_view_ = new QLabel("Chiếu Bằng (Top)", this);
    lbl_current_view_->setStyleSheet("font-weight: bold; color: #58a6ff; font-size: 12px;");
    lbl_view_normal_ = new QLabel("Normal: (0, 0, 1)", this);
    lbl_view_depth_ = new QLabel("Depth Z: 0.000 mm", this);

    form_view_info->addRow("Mặt chiếu hiện tại:", lbl_current_view_);
    form_view_info->addRow("Hướng nhìn (Normal):", lbl_view_normal_);
    form_view_info->addRow("Vị trí chiều sâu:", lbl_view_depth_);
    view_vbox->addLayout(form_view_info);

    chk_show_hidden_ = new QCheckBox("Hiện nét khuất (Nét đứt nét tham chiếu)", this);
    chk_show_hidden_->setChecked(true);
    view_vbox->addWidget(chk_show_hidden_);

    main_layout->addWidget(grp_views);

    // 4. Dispensing Paths on Active View
    auto* grp_paths = new QGroupBox("📍 Đường Keo 2D Sketch Trên Mặt Chiếu", this);
    auto* form_paths = new QFormLayout(grp_paths);
    form_paths->setSpacing(5);

    lbl_selected_paths_ = new QLabel("0 đường đã chọn (Tổng: 0)", this);
    lbl_selected_paths_->setStyleSheet("font-weight: bold; color: #3fb950; font-size: 12px;");
    lbl_total_length_ = new QLabel("0.000 mm", this);

    form_paths->addRow("Đường keo chọn:", lbl_selected_paths_);
    form_paths->addRow("Tổng chiều dài:", lbl_total_length_);

    auto* h_path_acts = new QHBoxLayout();
    btn_select_all_ = new QPushButton("✅ Chọn tất cả", this);
    btn_clear_all_ = new QPushButton("❌ Bỏ chọn", this);
    btn_fit_view_ = new QPushButton("🔍 Zoom vừa", this);
    h_path_acts->addWidget(btn_select_all_);
    h_path_acts->addWidget(btn_clear_all_);
    h_path_acts->addWidget(btn_fit_view_);
    form_paths->addRow(h_path_acts);

    main_layout->addWidget(grp_paths);

    // 5. Output / Export Actions
    auto* grp_export = new QGroupBox("💾 Xuất Dữ Liệu Keo (Vision Output)", this);
    auto* export_layout = new QVBoxLayout(grp_export);
    export_layout->setSpacing(6);

    btn_export_json_ = new QPushButton("💾 Xuất Dữ Liệu JSON (Tâm, Hướng, Điểm)...", this);
    btn_export_json_->setStyleSheet("background-color: #238636; color: white; font-weight: bold; padding: 8px; border-radius: 4px; font-size: 12px;");
    btn_export_csv_ = new QPushButton("📊 Xuất Bảng Tọa độ CSV...", this);
    btn_export_csv_->setStyleSheet("background-color: #1f6feb; color: white; font-weight: bold; padding: 7px; border-radius: 4px;");

    export_layout->addWidget(btn_export_json_);
    export_layout->addWidget(btn_export_csv_);
    main_layout->addWidget(grp_export);

    main_layout->addStretch();

    // Default select Top view button
    if (view_btns_[static_cast<int>(StdView::Top)]) {
        view_btns_[static_cast<int>(StdView::Top)]->setChecked(true);
    }

    // Connect internal button events
    connect(btn_open_step_, &QPushButton::clicked, this, &JobPanel::openStepRequested);
    connect(btn_select_all_, &QPushButton::clicked, this, &JobPanel::selectAllSketchRequested);
    connect(btn_clear_all_, &QPushButton::clicked, this, &JobPanel::clearSelectionRequested);
    connect(btn_fit_view_, &QPushButton::clicked, this, &JobPanel::fitViewRequested);
    connect(chk_show_hidden_, &QCheckBox::toggled, this, &JobPanel::toggleHiddenLinesRequested);
    connect(btn_export_json_, &QPushButton::clicked, this, &JobPanel::exportJsonRequested);
    connect(btn_export_csv_, &QPushButton::clicked, this, &JobPanel::exportCsvRequested);

    connect(view_btn_group_, &QButtonGroup::idClicked, this, [this](int id) {
        if (id >= 0 && id < kStdViewCount) {
            emit viewSelected(static_cast<StdView>(id));
        }
    });
}

void JobPanel::set_model_info(const StepModelInfo& info) {
    edit_step_path_->setText(QString::fromStdString(info.filepath));
    lbl_solids_->setText(QString::number(info.solid_count));
    lbl_sketch_curves_->setText(QString("%1 đường (Chưa body hóa — Có thể chọn)").arg(info.unbodied_curve_count));
    lbl_body_edges_->setText(QString("%1 nét (Solid Body — Chỉ tham chiếu)").arg(info.body_edge_count));

    QString bbox = QString("[%1, %2, %3] đến [%4, %5, %6] mm")
        .arg(info.bbox_min.x, 0, 'f', 1)
        .arg(info.bbox_min.y, 0, 'f', 1)
        .arg(info.bbox_min.z, 0, 'f', 1)
        .arg(info.bbox_max.x, 0, 'f', 1)
        .arg(info.bbox_max.y, 0, 'f', 1)
        .arg(info.bbox_max.z, 0, 'f', 1);
    lbl_bbox_->setText(bbox);
}

void JobPanel::set_active_view(StdView view, double depth_mm) {
    int idx = static_cast<int>(view);
    if (idx >= 0 && idx < kStdViewCount && view_btns_[idx]) {
        if (!view_btns_[idx]->isChecked()) {
            view_btns_[idx]->setChecked(true);
        }
    }

    const WorkingFace frame = std_view_frame(view);
    lbl_current_view_->setText(QString("%1 (%2)")
        .arg(QString::fromUtf8(std_view_name_vi(view)))
        .arg(std_view_name_en(view)));

    lbl_view_normal_->setText(QString("Normal: (%1, %2, %3)")
        .arg(frame.normal.x, 0, 'f', 2)
        .arg(frame.normal.y, 0, 'f', 2)
        .arg(frame.normal.z, 0, 'f', 2));

    lbl_view_depth_->setText(QString("Chiều sâu (Depth): %1 mm").arg(depth_mm, 0, 'f', 3));
}

void JobPanel::set_paths_info(size_t selected_count, size_t total_contours, double total_length_mm) {
    lbl_selected_paths_->setText(QString("%1 đường đã chọn (Tổng: %2 nét sketch)")
        .arg(selected_count)
        .arg(total_contours));
    lbl_total_length_->setText(QString("%1 mm").arg(total_length_mm, 0, 'f', 3));
}

std::string JobPanel::job_name() const {
    return edit_job_name_->text().toStdString();
}

} // namespace glue
