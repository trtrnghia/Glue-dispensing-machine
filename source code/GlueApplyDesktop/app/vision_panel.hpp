#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QImage>
#include "shared_types/vision_types.hpp"

namespace glue {

class VisionPanel : public QWidget {
    Q_OBJECT

public:
    explicit VisionPanel(QWidget* parent = nullptr);

    VisionConfig get_vision_config() const;
    void set_template_preview(const cv::Mat& model_img);
    void set_match_result(const MatchResult& result, const std::string& safety_msg);

    // Simulation parameters
    double sim_dx() const;
    double sim_dy() const;
    double sim_theta_deg() const;
    bool sim_distortion() const;
    int sim_noise() const;

signals:
    void generateTemplateRequested();
    void generateSimulationRequested();
    void runMatcherRequested();

private:
    // Config controls
    QDoubleSpinBox* spin_px_per_mm_;
    QSpinBox* spin_padding_;
    QSpinBox* spin_pyramid_levels_;
    QDoubleSpinBox* spin_score_threshold_;
    QPushButton* btn_generate_template_;
    QLabel* lbl_tpl_preview_;

    // Simulation controls
    QDoubleSpinBox* spin_sim_dx_;
    QDoubleSpinBox* spin_sim_dy_;
    QDoubleSpinBox* spin_sim_theta_;
    QCheckBox* chk_sim_distortion_;
    QSpinBox* spin_sim_noise_;
    QPushButton* btn_generate_simulation_;
    QPushButton* btn_run_matcher_;

    // Results
    QLabel* lbl_match_score_;
    QLabel* lbl_match_pose_;
    QLabel* lbl_match_time_;
    QLabel* lbl_safety_status_;

    void setup_ui();
};

} // namespace glue

