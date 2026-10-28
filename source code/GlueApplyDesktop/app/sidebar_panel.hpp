#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGroupBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QScrollArea>

#include "shared_types/projection_view.hpp"
#include "shared_types/glue_path.hpp"
#include "shared_types/vision_types.hpp"
#include "cad_engine/step_reader.hpp"

namespace glue {

class SidebarPanel : public QWidget {
    Q_OBJECT

public:
    explicit SidebarPanel(QWidget* parent = nullptr);

    void set_model_info(const StepModelInfo& info);
    void set_active_view(StdView view, double depth_mm = 0.0);
    void set_glue_path_set(const GluePathSet& path_set);
    void set_template_preview(const VisionTemplate& tpl);

    std::string job_name() const;
    VisionConfig vision_config() const;
    const GluePathSet& current_path_set() const { return current_path_set_; }

signals:
    void openStepRequested();
    void viewSelected(StdView view);
    void homeViewRequested();
    void selectAllSketchRequested();
    void clearSelectionRequested();
    void fitViewRequested();

    // Export signals
    void exportPackageRequested();
    void exportPathJsonRequested();
    void exportPathCsvRequested();
    void exportTemplatePngRequested();
    void exportTemplateJsonRequested();
    void exportDxfRequested();
    void templateConfigChanged();

public slots:
    void onDropdownViewChanged(int index);

private:
    GluePathSet current_path_set_;
    VisionTemplate current_template_;

    // 1. Model Info
    QLineEdit* edit_job_name_;
    QLineEdit* edit_step_path_;
    QPushButton* btn_open_step_;
    QLabel* lbl_solids_;
    QLabel* lbl_sketch_curves_;
    QLabel* lbl_body_edges_;
    QLabel* lbl_bbox_;

    // 2. Dispensing Plane (Segmented Grid + Dropdown)
    QPushButton* btn_view_top_;
    QPushButton* btn_view_bottom_;
    QPushButton* btn_view_front_;
    QPushButton* btn_view_back_;
    QPushButton* btn_view_left_;
    QPushButton* btn_view_right_;
    QPushButton* btn_view_iso_;
    std::vector<QPushButton*> view_buttons_;

    QComboBox* combo_views_;
    QLabel* lbl_plane_normal_;
    QLabel* lbl_plane_depth_;

    // 3. Glue Path Info
    QLabel* lbl_selected_paths_;
    QLabel* lbl_center_coords_;
    QLabel* lbl_principal_angle_;
    QLabel* lbl_start_tangent_;
    QLabel* lbl_winding_dir_;
    QLabel* lbl_total_length_;
    QLabel* lbl_total_points_;
    QPushButton* btn_select_all_;
    QPushButton* btn_clear_all_;
    QPushButton* btn_fit_view_;
    QPushButton* btn_next_to_export_;

    // 4. Vision Template Settings
    QDoubleSpinBox* spin_px_per_mm_;
    QSpinBox* spin_padding_px_;
    QSpinBox* spin_line_thick_;
    QSpinBox* spin_pyramid_levels_;
    QLabel* lbl_template_dims_;
    QLabel* lbl_template_bounds_;
    QLabel* lbl_template_img_preview_;

    // 5. Export Actions
    QPushButton* btn_export_package_;
    QPushButton* btn_export_path_json_;
    QPushButton* btn_export_path_csv_;
    QPushButton* btn_export_template_png_;
    QPushButton* btn_export_template_json_;
    QPushButton* btn_export_dxf_;
    QPushButton* btn_back_to_path_;

    // 6. Preview Tabs
    QTabWidget* main_tabs_;
    QTabWidget* tab_previews_;
    QTextEdit* text_path_json_;
    QTextEdit* text_path_csv_;
    QTextEdit* text_template_json_;
    QTextEdit* text_halcon_code_;
    QPushButton* btn_copy_json_;
    QPushButton* btn_copy_csv_;
    QPushButton* btn_copy_template_;
    QPushButton* btn_copy_halcon_;

    void setup_ui();
    void update_previews();
    void highlight_active_view_button(int index);
};

} // namespace glue
