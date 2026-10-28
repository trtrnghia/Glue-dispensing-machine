#pragma once

#include <QMainWindow>
#include <QDockWidget>
#include <QTextEdit>
#include <QStatusBar>
#include <QLabel>
#include <QComboBox>
#include <memory>

#include "cad_viewer.hpp"
#include "sidebar_panel.hpp"
#include "cad_engine/step_reader.hpp"
#include "shared_types/projection_view.hpp"
#include "shared_types/glue_path.hpp"
#include "shared_types/logger.hpp"
#include "vision_generator/raster_generator.hpp"
#include "vision_generator/template_trainer.hpp"

namespace glue {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    void load_step_file(const std::string& filepath);

private slots:
    void onOpenStep();
    void onProjectionChanged(StdView view, const WorkingFace& frame);
    void onPathsChanged(const GluePathSet& path_set);

    // Streamlined Export Actions
    void onExportPackage();
    void onExportPathJson();
    void onExportPathCsv();
    void onExportTemplatePng();
    void onExportTemplateJson();
    void onExportDxf();

    void onStatusMessage(const QString& msg);

    // View & Selection actions
    void onViewSelected(StdView view);
    void onSelectAllSketch();
    void onClearSelection();
    void onFitView();

private:
    StepReader step_reader_;
    GluePathSet current_path_set_;
    VisionTemplate current_template_;

    // Central 3D / Orthographic CAD Viewer
    CadViewer* cad_viewer_;

    // Unified Left Sidebar Control Panel
    SidebarPanel* sidebar_panel_;

    // Toolbar Dropdown View Selector
    QComboBox* combo_views_;

    // Bottom log dock
    QDockWidget* dock_log_;
    QTextEdit* text_log_;

    // Status bar & actions
    QLabel* status_prompt_label_;
    QLabel* status_model_chip_;
    QLabel* status_stats_chip_;
    QLabel* status_units_chip_;

    void setup_ui();
    void setup_logging();
    void append_log(LogLevel level, const std::string& tag, const std::string& msg);
    VisionTemplate generate_active_template();
};

} // namespace glue
