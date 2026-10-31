#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QTabWidget>
#include "shared_types/glue_path.hpp"
#include "shared_types/trajectory_output.hpp"

namespace glue {

class MotionPanel : public QWidget {
    Q_OBJECT

public:
    explicit MotionPanel(QWidget* parent = nullptr);

    void set_glue_path_set(const GluePathSet& path_set);
    const GluePathSet& get_glue_path_set() const { return current_path_set_; }

    // Backward-compatible method if needed
    void set_trajectory_output(const TrajectoryOutput& output);

signals:
    void exportJsonRequested();
    void exportCsvRequested();
    void exportTxtRequested();
    void copyToClipboardRequested();

private:
    GluePathSet current_path_set_;

    // 1. Projection view info
    QLabel* lbl_view_name_;
    QLabel* lbl_normal_vec_;
    QLabel* lbl_axes_local_;

    // 2. Center display (Tâm của path)
    QLabel* lbl_center_coords_;
    QLabel* lbl_depth_coord_;

    // 3. Direction display (Hướng của path)
    QLabel* lbl_principal_angle_;
    QLabel* lbl_start_tangent_;
    QLabel* lbl_winding_dir_;

    // 4. Paths summary (Đường path)
    QLabel* lbl_total_paths_;
    QLabel* lbl_total_length_;
    QLabel* lbl_total_points_;

    // 5. Output Preview (Dữ liệu xuất)
    QTabWidget* tab_previews_;
    QTextEdit* text_json_preview_;
    QTextEdit* text_csv_preview_;

    // 6. Action buttons
    QPushButton* btn_export_json_;
    QPushButton* btn_export_csv_;
    QPushButton* btn_export_txt_;
    QPushButton* btn_copy_clipboard_;

    void setup_ui();
};

} // namespace glue
