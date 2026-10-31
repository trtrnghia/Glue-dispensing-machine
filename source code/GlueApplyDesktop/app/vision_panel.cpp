#include "vision_panel.hpp"
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPixmap>

namespace glue {

VisionPanel::VisionPanel(QWidget* parent) : QWidget(parent) {
    setup_ui();
}

void VisionPanel::setup_ui() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setSpacing(8);

    // 1. Template Generation Config
    auto* grp_cfg = new QGroupBox("Template Generation", this);
    auto* form_cfg = new QFormLayout(grp_cfg);

    spin_px_per_mm_ = new QDoubleSpinBox(this);
    spin_px_per_mm_->setRange(0.5, 50.0);
    spin_px_per_mm_->setValue(5.0);
    spin_px_per_mm_->setSingleStep(0.5);

    spin_padding_ = new QSpinBox(this);
    spin_padding_->setRange(10, 200);
    spin_padding_->setValue(40);

    spin_pyramid_levels_ = new QSpinBox(this);
    spin_pyramid_levels_->setRange(1, 5);
    spin_pyramid_levels_->setValue(3);

    spin_score_threshold_ = new QDoubleSpinBox(this);
    spin_score_threshold_->setRange(0.1, 1.0);
    spin_score_threshold_->setValue(0.82);
    spin_score_threshold_->setSingleStep(0.01);

    btn_generate_template_ = new QPushButton("Generate Template from CAD", this);
    btn_generate_template_->setStyleSheet("background-color: #1976d2; color: white; font-weight: bold;");

    form_cfg->addRow("Pixels / mm:", spin_px_per_mm_);
    form_cfg->addRow("Padding (px):", spin_padding_);
    form_cfg->addRow("Pyramid Levels:", spin_pyramid_levels_);
    form_cfg->addRow("Score Threshold:", spin_score_threshold_);
    form_cfg->addRow(btn_generate_template_);

    lbl_tpl_preview_ = new QLabel("Template Preview", this);
    lbl_tpl_preview_->setAlignment(Qt::AlignCenter);
    lbl_tpl_preview_->setMinimumSize(120, 100);
    lbl_tpl_preview_->setStyleSheet("border: 1px solid #555; background-color: #111;");
    form_cfg->addRow(lbl_tpl_preview_);

    main_layout->addWidget(grp_cfg);

    // 2. Vision Simulation Mode
    auto* grp_sim = new QGroupBox("Simulation Mode (Virtual Camera)", this);
    auto* form_sim = new QFormLayout(grp_sim);

    spin_sim_dx_ = new QDoubleSpinBox(this);
    spin_sim_dx_->setRange(-200.0, 200.0);
    spin_sim_dx_->setValue(20.0);

    spin_sim_dy_ = new QDoubleSpinBox(this);
    spin_sim_dy_->setRange(-200.0, 200.0);
    spin_sim_dy_->setValue(-15.0);

    spin_sim_theta_ = new QDoubleSpinBox(this);
    spin_sim_theta_->setRange(-180.0, 180.0);
    spin_sim_theta_->setValue(25.0);

    chk_sim_distortion_ = new QCheckBox("Simulate Tilt / Perspective Distortion", this);
    spin_sim_noise_ = new QSpinBox(this);
    spin_sim_noise_->setRange(0, 100);
    spin_sim_noise_->setValue(10);

    btn_generate_simulation_ = new QPushButton("1. Generate Synthetic Image", this);
    btn_run_matcher_ = new QPushButton("2. Run Vision Matcher", this);
    btn_run_matcher_->setStyleSheet("background-color: #f57c00; color: white; font-weight: bold;");

    form_sim->addRow("Offset X (px):", spin_sim_dx_);
    form_sim->addRow("Offset Y (px):", spin_sim_dy_);
    form_sim->addRow("Rotation (°):", spin_sim_theta_);
    form_sim->addRow(chk_sim_distortion_);
    form_sim->addRow("Noise Level:", spin_sim_noise_);
    form_sim->addRow(btn_generate_simulation_);
    form_sim->addRow(btn_run_matcher_);

    main_layout->addWidget(grp_sim);

    // 3. Match Diagnostics
    auto* grp_res = new QGroupBox("Matcher Diagnostics", this);
    auto* form_res = new QFormLayout(grp_res);

    lbl_safety_status_ = new QLabel("IDLE", this);
    lbl_safety_status_->setStyleSheet("font-weight: bold; color: gray;");
    lbl_match_score_ = new QLabel("-", this);
    lbl_match_pose_ = new QLabel("-", this);
    lbl_match_time_ = new QLabel("-", this);

    form_res->addRow("Interlock Status:", lbl_safety_status_);
    form_res->addRow("Score:", lbl_match_score_);
    form_res->addRow("Estimated Pose:", lbl_match_pose_);
    form_res->addRow("Time (ms):", lbl_match_time_);

    main_layout->addWidget(grp_res);
    main_layout->addStretch();

    connect(btn_generate_template_, &QPushButton::clicked, this, &VisionPanel::generateTemplateRequested);
    connect(btn_generate_simulation_, &QPushButton::clicked, this, &VisionPanel::generateSimulationRequested);
    connect(btn_run_matcher_, &QPushButton::clicked, this, &VisionPanel::runMatcherRequested);
}

VisionConfig VisionPanel::get_vision_config() const {
    VisionConfig cfg;
    cfg.pixels_per_mm = spin_px_per_mm_->value();
    cfg.padding_px = spin_padding_->value();
    cfg.pyramid_levels = spin_pyramid_levels_->value();
    cfg.match_score_threshold = spin_score_threshold_->value();
    return cfg;
}

void VisionPanel::set_template_preview(const cv::Mat& model_img) {
    if (model_img.empty()) {
        lbl_tpl_preview_->setText("Empty Template");
        return;
    }
    QImage qimg(model_img.data, model_img.cols, model_img.rows, static_cast<int>(model_img.step), QImage::Format_Grayscale8);
    QPixmap pix = QPixmap::fromImage(qimg).scaled(140, 110, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    lbl_tpl_preview_->setPixmap(pix);
}

void VisionPanel::set_match_result(const MatchResult& result, const std::string& safety_msg) {
    lbl_match_score_->setText(QString::number(result.score, 'f', 4));
    lbl_match_pose_->setText(QString("(u=%1, v=%2, θ=%3°)")
        .arg(result.u_px, 0, 'f', 1)
        .arg(result.v_px, 0, 'f', 1)
        .arg(result.theta_deg, 0, 'f', 1));
    lbl_match_time_->setText(QString("%1 ms").arg(result.match_time_ms, 0, 'f', 2));

    if (result.valid) {
        lbl_safety_status_->setText("VALID MATCH (Dispensing Permitted)");
        lbl_safety_status_->setStyleSheet("font-weight: bold; color: #2e7d32;");
    } else {
        lbl_safety_status_->setText("REJECTED (Interlock Active - No Dispensing)");
        lbl_safety_status_->setStyleSheet("font-weight: bold; color: #c62828;");
    }
}

double VisionPanel::sim_dx() const { return spin_sim_dx_->value(); }
double VisionPanel::sim_dy() const { return spin_sim_dy_->value(); }
double VisionPanel::sim_theta_deg() const { return spin_sim_theta_->value(); }
bool VisionPanel::sim_distortion() const { return chk_sim_distortion_->isChecked(); }
int VisionPanel::sim_noise() const { return spin_sim_noise_->value(); }

} // namespace glue

