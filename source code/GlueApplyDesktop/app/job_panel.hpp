#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QButtonGroup>
#include <QToolButton>
#include <QCheckBox>
#include "shared_types/projection_view.hpp"
#include "cad_engine/step_reader.hpp"

namespace glue {

class JobPanel : public QWidget {
    Q_OBJECT

public:
    explicit JobPanel(QWidget* parent = nullptr);

    void set_model_info(const StepModelInfo& info);
    void set_active_view(StdView view, double depth_mm = 0.0);
    void set_paths_info(size_t selected_count, size_t total_contours, double total_length_mm);

    std::string job_name() const;

signals:
    void openStepRequested();
    void viewSelected(StdView view);
    void selectAllSketchRequested();
    void clearSelectionRequested();
    void fitViewRequested();
    void toggleHiddenLinesRequested(bool show);
    void exportJsonRequested();
    void exportCsvRequested();

private:
    QLineEdit* edit_job_name_;
    QLineEdit* edit_step_path_;
    QPushButton* btn_open_step_;

    // CAD Model Info
    QLabel* lbl_solids_;
    QLabel* lbl_sketch_curves_;
    QLabel* lbl_body_edges_;
    QLabel* lbl_bbox_;

    // 6-View Projection Selection
    QButtonGroup* view_btn_group_;
    std::array<QToolButton*, kStdViewCount> view_btns_{};
    QLabel* lbl_current_view_;
    QLabel* lbl_view_normal_;
    QLabel* lbl_view_depth_;
    QCheckBox* chk_show_hidden_;

    // 2D Sketch Paths
    QLabel* lbl_selected_paths_;
    QLabel* lbl_total_length_;
    QPushButton* btn_select_all_;
    QPushButton* btn_clear_all_;
    QPushButton* btn_fit_view_;

    // Export Buttons
    QPushButton* btn_export_json_;
    QPushButton* btn_export_csv_;

    void setup_ui();
};

} // namespace glue
