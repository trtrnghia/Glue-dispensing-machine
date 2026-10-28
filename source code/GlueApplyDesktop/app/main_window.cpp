#include "main_window.hpp"
#include "shared_types/logger.hpp"
#include "cad_engine/view_projector.hpp"
#include "cad_engine/dxf_exporter.hpp"

#include <QFileDialog>
#include <QMessageBox>
#include <QMenuBar>
#include <QToolBar>
#include <QSplitter>
#include <QTime>
#include <filesystem>
#include <fstream>
#include <opencv2/imgcodecs.hpp>

namespace glue {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("GlueApplyDesktop — Trình Nạp STEP, Chọn Mặt & Xuất Quỹ Đạo Keo / Vision Template");
    resize(1440, 920);

    setup_ui();
    setup_logging();

    GLUE_LOG_INFO("App", "Khởi tạo GlueApplyDesktop thành công. Sẵn sàng nạp mô hình CAD STEP.");
}

MainWindow::~MainWindow() = default;

void MainWindow::setup_ui() {
    cad_viewer_ = new CadViewer(this);
    sidebar_panel_ = new SidebarPanel(this);

    // ========================================================
    // 1. Menu Bar
    // ========================================================
    auto* menu_file = menuBar()->addMenu("&File");
    menu_file->addAction("Mở file STEP...", this, &MainWindow::onOpenStep, QKeySequence::Open);
    menu_file->addSeparator();
    menu_file->addAction("📦 Xuất Trọn Gói Cho Vision Matching...", this, &MainWindow::onExportPackage, QKeySequence(Qt::CTRL | Qt::Key_E));
    menu_file->addAction("📐 Xuất File CAD DXF Cho Halcon (XLD)...", this, &MainWindow::onExportDxf);
    menu_file->addAction("💾 Xuất Dữ Liệu Keo JSON...", this, &MainWindow::onExportPathJson, QKeySequence(Qt::CTRL | Qt::Key_S));
    menu_file->addAction("📊 Xuất Bảng Tọa Độ CSV...", this, &MainWindow::onExportPathCsv);
    menu_file->addAction("🖼️ Xuất Ảnh Raster Template PNG...", this, &MainWindow::onExportTemplatePng);
    menu_file->addAction("📄 Xuất Vision Features JSON...", this, &MainWindow::onExportTemplateJson);
    menu_file->addSeparator();
    menu_file->addAction("Thoát", this, &QWidget::close, QKeySequence::Quit);

    auto* menu_view = menuBar()->addMenu("&Mặt Chiếu");
    menu_view->addAction("⬇️ Chiếu Bằng (Top View +Z)", this, [this]() { onViewSelected(StdView::Top); }, QKeySequence(Qt::Key_1));
    menu_view->addAction("⬆️ Chiếu Đáy (Bottom View -Z)", this, [this]() { onViewSelected(StdView::Bottom); }, QKeySequence(Qt::Key_2));
    menu_view->addAction("➡️ Chiếu Đứng (Front View -Y)", this, [this]() { onViewSelected(StdView::Front); }, QKeySequence(Qt::Key_3));
    menu_view->addAction("⬅️ Chiếu Sau (Back View +Y)", this, [this]() { onViewSelected(StdView::Back); }, QKeySequence(Qt::Key_4));
    menu_view->addAction("👈 Cạnh Trái (Left View -X)", this, [this]() { onViewSelected(StdView::Left); }, QKeySequence(Qt::Key_5));
    menu_view->addAction("👉 Cạnh Phải (Right View +X)", this, [this]() { onViewSelected(StdView::Right); }, QKeySequence(Qt::Key_6));
    menu_view->addSeparator();
    menu_view->addAction("🏠 Góc nhìn Isometric (Home 3D)", cad_viewer_, &CadViewer::home_view, QKeySequence(Qt::Key_F6));
    menu_view->addAction("🔍 Zoom Vừa Khung (Fit All)", cad_viewer_, &CadViewer::fit_all, QKeySequence(Qt::Key_Home));

    auto* menu_style = menu_view->addMenu("🎨 Kiểu Hiển Thị (Visual Style)");
    menu_style->addAction("⬛ Shaded with Edges (Mặc định)", cad_viewer_, &CadViewer::set_visual_style_shaded_with_edges);
    menu_style->addAction("⬜ Shaded (Không viền)", cad_viewer_, &CadViewer::set_visual_style_shaded);
    menu_style->addAction("📐 Wireframe (Khung dây)", cad_viewer_, &CadViewer::set_visual_style_wireframe);

    auto* menu_path = menuBar()->addMenu("&Đường Keo Sketch");
    menu_path->addAction("✅ Chọn Tất Cả Nét 2D Sketch", this, &MainWindow::onSelectAllSketch, QKeySequence(Qt::CTRL | Qt::Key_A));
    menu_path->addAction("❌ Hủy Chọn Tất Cả", this, &MainWindow::onClearSelection, QKeySequence(Qt::Key_Escape));

    // ========================================================
    // 2. Toolbar
    // ========================================================
    // ========================================================
    // 2. Toolbar
    // ========================================================
    auto* toolbar = addToolBar("Autodesk Ribbon Toolbar");
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(18, 18));
    toolbar->setStyleSheet("QToolBar { spacing: 6px; padding: 4px 8px; }");

    toolbar->addAction("📁 Mở STEP", this, &MainWindow::onOpenStep);
    toolbar->addSeparator();

    auto* lbl_combo = new QLabel(" 🎯 Mặt Chiếu: ", toolbar);
    lbl_combo->setStyleSheet("font-weight: bold; color: #38BDF8; font-size: 12px;");
    toolbar->addWidget(lbl_combo);

    combo_views_ = new QComboBox(toolbar);
    combo_views_->addItem("⬇️ Chiếu Bằng (Top View, +Z)");
    combo_views_->addItem("⬆️ Chiếu Đáy (Bottom View, -Z)");
    combo_views_->addItem("➡️ Chiếu Đứng (Front View, -Y)");
    combo_views_->addItem("⬅️ Chiếu Sau (Back View, +Y)");
    combo_views_->addItem("👈 Cạnh Trái (Left View, -X)");
    combo_views_->addItem("👉 Cạnh Phải (Right View, +X)");
    combo_views_->addItem("🏠 Góc nhìn Isometric (Home 3D)");
    combo_views_->setStyleSheet(
        "QComboBox { background-color: #0F172A; color: white; border: 1px solid #334155; border-radius: 4px; padding: 4px 8px; font-weight: bold; min-width: 210px; font-size: 12px; }"
        "QComboBox:hover { background-color: #1E293B; border-color: #38BDF8; }"
        "QComboBox QAbstractItemView { background-color: #0F172A; color: white; selection-background-color: #0284C7; selection-color: white; border: 1px solid #38BDF8; }"
    );
    toolbar->addWidget(combo_views_);

    toolbar->addAction("🔍 Zoom Vừa", cad_viewer_, &CadViewer::fit_all);
    toolbar->addAction("🏠 Home 3D", cad_viewer_, &CadViewer::home_view);

    auto* btn_style = new QToolButton(toolbar);
    btn_style->setText("🎨 Kiểu Hiển Thị");
    btn_style->setPopupMode(QToolButton::InstantPopup);
    btn_style->setStyleSheet(
        "QToolButton { background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 4px 8px; font-weight: 500; font-size: 11px; color: #E2E8F0; }"
        "QToolButton:hover { background-color: #334155; border-color: #38BDF8; color: white; }"
    );
    auto* menu_style_tb = new QMenu(btn_style);
    menu_style_tb->addAction("⬛ Shaded with Edges", cad_viewer_, &CadViewer::set_visual_style_shaded_with_edges);
    menu_style_tb->addAction("⬜ Shaded (Không viền)", cad_viewer_, &CadViewer::set_visual_style_shaded);
    menu_style_tb->addAction("📐 Wireframe (Khung dây)", cad_viewer_, &CadViewer::set_visual_style_wireframe);
    btn_style->setMenu(menu_style_tb);
    toolbar->addWidget(btn_style);
    toolbar->addSeparator();

    toolbar->addAction("✅ Chọn Sketch", this, &MainWindow::onSelectAllSketch);
    toolbar->addAction("❌ Bỏ Chọn", this, &MainWindow::onClearSelection);
    toolbar->addSeparator();

    auto* act_export = toolbar->addAction("📦 Xuất Trọn Gói", this, &MainWindow::onExportPackage);
    auto* btn_export_widget = toolbar->widgetForAction(act_export);
    if (btn_export_widget) {
        btn_export_widget->setStyleSheet(
            "QToolButton { background-color: #059669; border: 1px solid #10B981; color: white; font-weight: bold; padding: 5px 12px; border-radius: 4px; }"
            "QToolButton:hover { background-color: #10B981; border-color: #34D399; }"
        );
    }

    toolbar->addAction("📐 DXF (XLD)", this, &MainWindow::onExportDxf);
    toolbar->addAction("💾 Path JSON", this, &MainWindow::onExportPathJson);
    toolbar->addAction("📊 Path CSV", this, &MainWindow::onExportPathCsv);
    toolbar->addAction("🖼️ Template PNG", this, &MainWindow::onExportTemplatePng);
    toolbar->addAction("📄 Features JSON", this, &MainWindow::onExportTemplateJson);

    // ========================================================
    // 3. Central Layout (Sidebar on LEFT, 3D CAD Canvas on RIGHT)
    // ========================================================
    sidebar_panel_->setMinimumWidth(380);
    sidebar_panel_->setMaximumWidth(450);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(sidebar_panel_);  // LEFT: Sidebar Control & Export Hub
    splitter->addWidget(cad_viewer_);     // RIGHT: Full-Screen 3D / Ortho Canvas
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({400, 1040});
    setCentralWidget(splitter);

    // ========================================================
    // 4. Bottom Log Dock
    // ========================================================
    dock_log_ = new QDockWidget("Nhật Ký & Chẩn Đoán (Diagnostics Log)", this);
    dock_log_->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetClosable);
    dock_log_->setMaximumHeight(130);
    text_log_ = new QTextEdit(dock_log_);
    text_log_->setReadOnly(true);
    text_log_->setFont(QFont("Consolas", 9));
    text_log_->setStyleSheet("background-color: #070A11; color: #E2E8F0; border: none;");
    dock_log_->setWidget(text_log_);
    addDockWidget(Qt::BottomDockWidgetArea, dock_log_);

    // ========================================================
    // 5. Status Bar
    // ========================================================
    status_prompt_label_ = new QLabel("💡 MMB: Pan | Cuộn: Zoom | Shift+MMB: Xoay 3D | Nhấp nét xanh để chọn/bỏ chọn keo.", this);
    status_prompt_label_->setStyleSheet("color: #38BDF8; font-weight: 500; margin-left: 8px; font-size: 12px;");
    statusBar()->addWidget(status_prompt_label_, 1);

    status_model_chip_ = new QLabel("📁 Chưa nạp model", this);
    status_model_chip_->setStyleSheet("background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 2px 8px; color: #94A3B8; font-size: 11px;");
    statusBar()->addPermanentWidget(status_model_chip_);

    status_stats_chip_ = new QLabel("🟢 0 đường keo", this);
    status_stats_chip_->setStyleSheet("background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 2px 8px; color: #94A3B8; font-size: 11px;");
    statusBar()->addPermanentWidget(status_stats_chip_);

    status_units_chip_ = new QLabel("📐 mm", this);
    status_units_chip_->setStyleSheet("background-color: #1E293B; border: 1px solid #334155; border-radius: 4px; padding: 2px 8px; color: #E2E8F0; font-family: Consolas, monospace; font-size: 11px; font-weight: bold;");
    statusBar()->addPermanentWidget(status_units_chip_);

    // ========================================================
    // 6. Signal-Slot Connections
    // ========================================================
    connect(combo_views_, QOverload<int>::of(&QComboBox::currentIndexChanged), cad_viewer_, &CadViewer::setViewIndex);

    connect(cad_viewer_, &CadViewer::projectionChanged, this, &MainWindow::onProjectionChanged);
    connect(cad_viewer_, &CadViewer::pathsChanged, this, &MainWindow::onPathsChanged);
    connect(cad_viewer_, &CadViewer::statusMessage, this, &MainWindow::onStatusMessage);

    // Sidebar Signals
    connect(sidebar_panel_, &SidebarPanel::openStepRequested, this, &MainWindow::onOpenStep);
    connect(sidebar_panel_, &SidebarPanel::viewSelected, this, &MainWindow::onViewSelected);
    connect(sidebar_panel_, &SidebarPanel::homeViewRequested, cad_viewer_, &CadViewer::home_view);
    connect(sidebar_panel_, &SidebarPanel::selectAllSketchRequested, this, &MainWindow::onSelectAllSketch);
    connect(sidebar_panel_, &SidebarPanel::clearSelectionRequested, this, &MainWindow::onClearSelection);
    connect(sidebar_panel_, &SidebarPanel::fitViewRequested, this, &MainWindow::onFitView);

    connect(sidebar_panel_, &SidebarPanel::exportPackageRequested, this, &MainWindow::onExportPackage);
    connect(sidebar_panel_, &SidebarPanel::exportDxfRequested, this, &MainWindow::onExportDxf);
    connect(sidebar_panel_, &SidebarPanel::exportPathJsonRequested, this, &MainWindow::onExportPathJson);
    connect(sidebar_panel_, &SidebarPanel::exportPathCsvRequested, this, &MainWindow::onExportPathCsv);
    connect(sidebar_panel_, &SidebarPanel::exportTemplatePngRequested, this, &MainWindow::onExportTemplatePng);
    connect(sidebar_panel_, &SidebarPanel::exportTemplateJsonRequested, this, &MainWindow::onExportTemplateJson);
    connect(sidebar_panel_, &SidebarPanel::templateConfigChanged, this, [this]() {
        generate_active_template();
    });
}

void MainWindow::setup_logging() {
    Logger::instance().add_sink([this](LogLevel level, const std::string& tag, const std::string& msg) {
        QMetaObject::invokeMethod(this, [this, level, tag, msg]() {
            append_log(level, tag, msg);
        }, Qt::QueuedConnection);
    });
}

void MainWindow::append_log(LogLevel level, const std::string& tag, const std::string& msg) {
    QString color = "#dcdcdc";
    switch (level) {
        case LogLevel::Info: color = "#4caf50"; break;
        case LogLevel::Warning: color = "#ff9800"; break;
        case LogLevel::Error: color = "#f44336"; break;
        case LogLevel::Debug: color = "#00bcd4"; break;
    }
    QString html = QString("<span style='color: gray;'>[%1]</span> "
                           "<span style='color: %2; font-weight: bold;'>[%3]</span> "
                           "<span style='color: #90caf9;'>[%4]</span> %5")
                           .arg(QTime::currentTime().toString("HH:mm:ss"))
                           .arg(color)
                           .arg(log_level_to_string(level))
                           .arg(QString::fromStdString(tag))
                           .arg(QString::fromStdString(msg).toHtmlEscaped());
    text_log_->append(html);
}

void MainWindow::onOpenStep() {
    QString path = QFileDialog::getOpenFileName(this, "Mở file CAD STEP", "", 
                                                "STEP Files (*.step *.stp);;All Files (*.*)");
    if (!path.isEmpty()) {
        load_step_file(path.toStdString());
    }
}

void MainWindow::load_step_file(const std::string& filepath) {
    try {
        step_reader_.load_file(filepath);
        sidebar_panel_->set_model_info(step_reader_.info());
        cad_viewer_->set_body_center(step_reader_.info().body_center);
        cad_viewer_->display_shape(step_reader_.body_shape(), step_reader_.unbodied_curves());

        std::string fn = std::filesystem::path(step_reader_.info().filepath).filename().string();
        status_model_chip_->setText(QString("📁 %1").arg(QString::fromStdString(fn)));
        status_model_chip_->setStyleSheet("background-color: #1E293B; border: 1px solid #38BDF8; border-radius: 4px; padding: 2px 8px; color: #38BDF8; font-weight: 600; font-size: 11px;");
        status_stats_chip_->setText(QString("🧱 %1 Solid | 🟢 %2 Sketch")
            .arg(step_reader_.info().solid_count)
            .arg(step_reader_.info().unbodied_curve_count));
        status_stats_chip_->setStyleSheet("background-color: #064E3B; border: 1px solid #059669; border-radius: 4px; padding: 2px 8px; color: #34D399; font-weight: 600; font-size: 11px;");
        status_units_chip_->setText("📐 mm");

        GLUE_LOG_INFO("App", "Đã nạp file STEP: " + filepath + 
                             " (Khối body: " + std::to_string(step_reader_.info().solid_count) + 
                             ", Nét 2D sketch: " + std::to_string(step_reader_.info().unbodied_curve_count) + ")");

        // Generate template representing the full object for initial view
        generate_active_template();

        if (step_reader_.info().unbodied_curve_count == 0) {
            onStatusMessage("ℹ️ Lưu ý: Mô hình không chứa đường sketch 2D rời rạc. Nét trên solid body KHÔNG được dùng làm đường keo.");
            GLUE_LOG_WARN("App", "Mô hình không có nét 2D sketch rời rạc. Nét body không được dùng làm đường keo.");
        } else {
            onStatusMessage(QString("✅ Đã nạp %1 nét 2D sketch (màu xanh). Nhấp chuột vào đường nét để chọn/bỏ chọn làm đường keo.")
                .arg(step_reader_.info().unbodied_curve_count));
        }
    } catch (const std::exception& e) {
        GLUE_LOG_ERROR("App", std::string("Lỗi đọc file STEP: ") + e.what());
        QMessageBox::critical(this, "Lỗi đọc STEP", e.what());
    }
}

void MainWindow::onProjectionChanged(StdView view, const WorkingFace& frame) {
    auto path_set = cad_viewer_->get_current_glue_path_set();
    current_path_set_ = path_set;
    sidebar_panel_->set_active_view(view, path_set.depth_mm);
    sidebar_panel_->set_glue_path_set(path_set);

    if (combo_views_->currentIndex() != static_cast<int>(view)) {
        combo_views_->blockSignals(true);
        combo_views_->setCurrentIndex(static_cast<int>(view));
        combo_views_->blockSignals(false);
    }

    // Auto-update full object template for newly chosen view
    generate_active_template();

    onStatusMessage(QString("🎯 Mặt chiếu đang chọn: %1 (Normal: [%2, %3, %4])")
        .arg(QString::fromUtf8(std_view_name_vi(view)))
        .arg(frame.normal.x, 0, 'f', 2)
        .arg(frame.normal.y, 0, 'f', 2)
        .arg(frame.normal.z, 0, 'f', 2));
}

void MainWindow::onPathsChanged(const GluePathSet& path_set) {
    current_path_set_ = path_set;
    sidebar_panel_->set_glue_path_set(path_set);

    double tot_len = 0.0;
    for (const auto& p : path_set.paths) {
        tot_len += p.length_mm;
    }

    if (path_set.paths.empty()) {
        status_stats_chip_->setText(QString("🧱 %1 Solid | ⚪ 0/%2 Paths")
            .arg(step_reader_.info().solid_count)
            .arg(step_reader_.info().unbodied_curve_count));
        status_stats_chip_->setStyleSheet("background-color: #1E293B; border: 1px solid #475569; border-radius: 4px; padding: 2px 8px; color: #94A3B8; font-size: 11px;");
        onStatusMessage("Chưa chọn đường keo nào. Nhấp vào đường 2D sketch màu xanh để chọn.");
    } else {
        status_stats_chip_->setText(QString("🟢 %1/%2 Paths (%3 mm)")
            .arg(path_set.paths.size())
            .arg(step_reader_.info().unbodied_curve_count)
            .arg(tot_len, 0, 'f', 1));
        status_stats_chip_->setStyleSheet("background-color: #064E3B; border: 1px solid #059669; border-radius: 4px; padding: 2px 8px; color: #34D399; font-weight: bold; font-size: 11px;");
        onStatusMessage(QString("✅ Đã chọn %1 đường keo. Tổng chiều dài: %2 mm.")
            .arg(path_set.paths.size())
            .arg(tot_len, 0, 'f', 2));
    }

    // Refresh template and preview overlay with updated paths
    generate_active_template();
}

void MainWindow::onViewSelected(StdView view) {
    cad_viewer_->set_standard_projection(view);
}

void MainWindow::onSelectAllSketch() {
    cad_viewer_->select_all_sketch_curves();
}

void MainWindow::onClearSelection() {
    cad_viewer_->clear_sketch_selection();
}

void MainWindow::onFitView() {
    cad_viewer_->fit_all();
}

void MainWindow::onStatusMessage(const QString& msg) {
    status_prompt_label_->setText("💡 " + msg);
}

VisionTemplate MainWindow::generate_active_template() {
    try {
        StdView view = cad_viewer_->current_projection_view();
        auto path_set = cad_viewer_->get_current_glue_path_set();
        current_path_set_ = path_set;

        VisionConfig vcfg = sidebar_panel_->vision_config();

        // 1. Direct mathematical HLR & facet projection from STEP body shape (100% headless, zero viewer dependency)
        ProjectionOptions opt;
        opt.compute_hidden = false;
        opt.deflection_mm = 0.05;

        BodyProjection body_proj;
        if (!step_reader_.body_shape().IsNull()) {
            body_proj = ViewProjector::project_body(step_reader_.body_shape(), view, opt);
        }

        // 2. Generate grayscale solid-shaded template + vivid green glue overlay
        RasterGenerator raster_gen(vcfg);
        current_template_ = raster_gen.generate_object_template(body_proj.visible, body_proj.facets, path_set.paths);

        // 3. Train multi-scale pyramid features for Halcon / Shape matching
        TrainerOptions topts;
        topts.pyramid_levels = vcfg.pyramid_levels;
        TemplateTrainer trainer(topts);
        trainer.train(current_template_);

        // 4. Update sidebar preview
        sidebar_panel_->set_template_preview(current_template_);
        return current_template_;
    } catch (const std::exception& e) {
        GLUE_LOG_ERROR("Vision", std::string("Lỗi tạo Vision Template: ") + e.what());
        return VisionTemplate();
    }
}

void MainWindow::onExportPackage() {
    auto path_set = cad_viewer_->get_current_glue_path_set();
    if (path_set.paths.empty()) {
        QMessageBox::warning(this, "Xuất Dữ Liệu Keo",
            "Chưa có đường keo 2D sketch nào được chọn trên mặt chiếu hiện tại.\n\n"
            "Vui lòng nhấp vào các đường nét 2D sketch màu xanh (hoặc bấm 'Chọn tất cả') trước khi xuất.");
        return;
    }

    QString target_dir = QFileDialog::getExistingDirectory(this, "Chọn Thư Mục Xuất Gói Dữ Liệu Cho Vision Matching");
    if (target_dir.isEmpty()) {
        return;
    }

    try {
        std::filesystem::path dir_path = target_dir.toStdString();
        std::string job = sidebar_panel_->job_name();
        std::string view_str = std_view_key(path_set.view);
        std::string base_prefix = job + "_" + view_str;

        // 1. Generate full active object template
        VisionTemplate tpl = generate_active_template();
        if (tpl.model_image.empty()) {
            throw std::runtime_error("Không thể trích xuất toàn bộ chi tiết object để tạo template.");
        }

        // 2. Path JSON (with template coordinate mapping)
        path_set.source_file = job;
        std::filesystem::path json_path = dir_path / (base_prefix + "_glue_paths.json");
        {
            std::ofstream out(json_path);
            if (!out.is_open()) throw std::runtime_error("Không thể ghi " + json_path.string());
            out << path_set.to_json(&tpl).dump(2);
        }

        // 3. Path CSV (with u_px, v_px coordinates)
        std::filesystem::path csv_path = dir_path / (base_prefix + "_glue_paths.csv");
        {
            std::ofstream out(csv_path);
            if (!out.is_open()) throw std::runtime_error("Không thể ghi " + csv_path.string());
            out << path_set.to_csv(&tpl);
        }

        // 4. Pure Object Raster Template for Halcon Matching (PNG)
        std::filesystem::path png_path = dir_path / (base_prefix + "_template_model.png");
        if (!cv::imwrite(png_path.string(), tpl.model_image)) {
            throw std::runtime_error("Không thể ghi ảnh raster template: " + png_path.string());
        }

        // 5. Annotated Preview Image with Glue Paths (PNG)
        std::filesystem::path preview_path = dir_path / (base_prefix + "_template_preview.png");
        if (!tpl.preview_image.empty()) {
            cv::imwrite(preview_path.string(), tpl.preview_image);
        }

        // 6. Template Features JSON
        std::filesystem::path features_path = dir_path / (base_prefix + "_template_features.json");
        {
            std::ofstream out(features_path);
            if (!out.is_open()) throw std::runtime_error("Không thể ghi " + features_path.string());
            out << tpl.to_json().dump(2);
        }

        // 7. Extract 2D projected body contours for Halcon XLD DXF export
        ProjectionOptions opt;
        opt.compute_hidden = false;
        opt.deflection_mm = 0.05;
        BodyProjection body_proj;
        if (!step_reader_.body_shape().IsNull()) {
            body_proj = ViewProjector::project_body(step_reader_.body_shape(), path_set.view, opt);
        }

        // 8. CAD Vector DXF in physical millimeters (mm) for Halcon create_shape_model_xld
        // IMPORTANT: Contains ONLY workpiece contours (CAD_CONTOURS). ZERO glue paths,
        // so Halcon matches bare physical workpiece accurately without trying to find glue paths!
        std::filesystem::path dxf_mm_path = dir_path / (base_prefix + "_template_model.dxf");
        DxfExporter::export_dxf_mm(dxf_mm_path.string(), body_proj.visible);

        // 9. CAD Vector DXF scaled in pixel coordinates matching camera frame (PURE CAD CONTOURS ONLY)
        std::filesystem::path dxf_px_path = dir_path / (base_prefix + "_template_model_px.dxf");
        DxfExporter::export_dxf_pixels(dxf_px_path.string(), body_proj.visible, tpl);

        // 10. Dedicated DXF for Glue Paths (mm)
        std::filesystem::path glue_dxf_path = dir_path / (base_prefix + "_glue_paths.dxf");
        DxfExporter::export_glue_paths_dxf_mm(glue_dxf_path.string(), path_set.paths);

        // 11. Dedicated DXF for Glue Paths (pixels)
        std::filesystem::path glue_dxf_px_path = dir_path / (base_prefix + "_glue_paths_px.dxf");
        DxfExporter::export_glue_paths_dxf_pixels(glue_dxf_px_path.string(), path_set.paths, tpl);

        // 12. Ready-to-run MVTec Halcon HDevelop project script (.hdev)
        std::filesystem::path hdev_path = dir_path / (base_prefix + "_halcon_shape_matching_xld.hdev");
        {
            std::ofstream out(hdev_path);
            if (out.is_open()) {
                out << DxfExporter::generate_halcon_hdev_script(job, dxf_mm_path.filename().string(), tpl.pixels_per_mm);
            }
        }

        // 13. Halcon XLD Integration Guide (Markdown)
        std::filesystem::path guide_path = dir_path / (base_prefix + "_halcon_matching_guide.md");
        {
            std::ofstream out(guide_path);
            if (out.is_open()) {
                out << DxfExporter::generate_halcon_guide_markdown(job, dxf_mm_path.filename().string(), tpl.pixels_per_mm, tpl);
            }
        }

        GLUE_LOG_INFO("App", "Đã xuất trọn gói dữ liệu matching Halcon XLD vào: " + dir_path.string());

        size_t total_pts = 0;
        for (const auto& p : path_set.paths) total_pts += p.points.size();

        QMessageBox::information(this, "Xuất Trọn Gói Thành Công Cho Halcon",
            QString("Đã xuất hoàn tất toàn bộ gói dữ liệu cho Halcon XLD & Robot:\n\n"
                    "⭐ VŨ KHÍ HALCON XLD (CHUẨN SUB-PIXEL CAO CẤP):\n"
                    "1. 📐 File CAD DXF (mm) cho create_shape_model_xld: %1\n"
                    "   (Chỉ chứa biên dạng phôi trần, ĐÃ TÁCH BỎ đường đi keo)\n"
                    "2. 📐 File CAD DXF (pixels) theo khung camera: %2\n"
                    "3. 🟢 File DXF Quỹ đạo keo riêng biệt (mm): %3\n"
                    "4. 💻 Script Halcon HDevelop mẫu (.hdev): %4\n"
                    "5. 📖 Tài liệu hướng dẫn kỹ sư Halcon (.md): %5\n\n"
                    "📦 DỮ LIỆU ĐƯỜNG KEO & RASTER:\n"
                    "6. 📄 Quỹ đạo keo + Tọa độ Pixel (JSON): %6\n"
                    "7. 📊 Bảng tọa độ mm & pixel (CSV): %7\n"
                    "8. 🖼️ Mẫu Object Toàn Phần 1-px (PNG): %8\n"
                    "9. 🎨 Ảnh Xem Trước Đường Keo (PNG): %9\n"
                    "10. 🧠 Đặc trưng Pyramid Đa Tầng (JSON): %10\n\n"
                    "• Mặt chiếu: %11\n"
                    "• Vùng CAD Object: [%12, %13] × [%14, %15] mm\n"
                    "• Kích thước Template: %16 × %17 px (k = %18 px/mm)\n"
                    "• Số đường keo: %19 (%20 điểm)")
            .arg(QString::fromStdString(dxf_mm_path.filename().string()))
            .arg(QString::fromStdString(dxf_px_path.filename().string()))
            .arg(QString::fromStdString(glue_dxf_path.filename().string()))
            .arg(QString::fromStdString(hdev_path.filename().string()))
            .arg(QString::fromStdString(guide_path.filename().string()))
            .arg(QString::fromStdString(json_path.filename().string()))
            .arg(QString::fromStdString(csv_path.filename().string()))
            .arg(QString::fromStdString(png_path.filename().string()))
            .arg(QString::fromStdString(preview_path.filename().string()))
            .arg(QString::fromStdString(features_path.filename().string()))
            .arg(QString::fromUtf8(std_view_name_vi(path_set.view)))
            .arg(tpl.cad_min_x, 0, 'f', 1).arg(tpl.cad_max_x, 0, 'f', 1)
            .arg(tpl.cad_min_y, 0, 'f', 1).arg(tpl.cad_max_y, 0, 'f', 1)
            .arg(tpl.width).arg(tpl.height)
            .arg(tpl.pixels_per_mm, 0, 'f', 1)
            .arg(path_set.paths.size())
            .arg(total_pts));

    } catch (const std::exception& e) {
        GLUE_LOG_ERROR("App", std::string("Lỗi khi xuất gói dữ liệu: ") + e.what());
        QMessageBox::critical(this, "Lỗi Xuất Gói", e.what());
    }
}

void MainWindow::onExportDxf() {
    auto path_set = cad_viewer_->get_current_glue_path_set();
    ProjectionOptions opt;
    opt.compute_hidden = false;
    opt.deflection_mm = 0.05;
    BodyProjection body_proj;
    if (!step_reader_.body_shape().IsNull()) {
        body_proj = ViewProjector::project_body(step_reader_.body_shape(), path_set.view, opt);
    }

    if (body_proj.visible.empty()) {
        QMessageBox::warning(this, "Xuất CAD DXF", "Chưa có dữ liệu hình học chi tiết để xuất DXF.");
        return;
    }

    QString default_fn = QString("template_model_%1_%2.dxf")
        .arg(QString::fromStdString(sidebar_panel_->job_name()))
        .arg(std_view_key(cad_viewer_->current_projection_view()));

    QString filepath = QFileDialog::getSaveFileName(this, "Xuất File CAD Vector Cho Halcon XLD (DXF)", default_fn, 
                                                    "AutoCAD DXF Files (*.dxf);;All Files (*.*)");
    if (!filepath.isEmpty()) {
        if (DxfExporter::export_dxf_mm(filepath.toStdString(), body_proj.visible)) {
            GLUE_LOG_INFO("App", "Đã xuất file CAD DXF cho Halcon XLD ra: " + filepath.toStdString());
            QMessageBox::information(this, "Xuất DXF Thành Công", 
                QString("Đã xuất thành công file CAD Vector DXF cho Halcon:\n%1\n\n"
                        "Lưu ý quan trọng: File này CHỈ chứa đường nét biên dạng hình học của phôi (CAD_CONTOURS), "
                        "đã tách bỏ đường đi keo để đảm bảo nhận diện chính xác 100% trên phôi thực tế.\n\n"
                        "Lệnh nạp vào Halcon:\n"
                        "read_contour_xld_dxf(Contours, '%2', [], [], DxfStatus)\n"
                        "create_shape_model_xld(Contours, 'auto', ..., ModelID)")
                .arg(filepath)
                .arg(QFileInfo(filepath).fileName()));
        } else {
            QMessageBox::critical(this, "Lỗi ghi file", "Không thể ghi file CAD DXF.");
        }
    }
}

void MainWindow::onExportPathJson() {
    auto path_set = cad_viewer_->get_current_glue_path_set();
    if (path_set.paths.empty()) {
        QMessageBox::warning(this, "Xuất Path JSON", "Chưa có đường keo nào được chọn.");
        return;
    }

    VisionTemplate tpl = generate_active_template();
    path_set.source_file = sidebar_panel_->job_name();
    QString default_fn = QString("glue_paths_%1_%2.json")
        .arg(QString::fromStdString(sidebar_panel_->job_name()))
        .arg(std_view_key(path_set.view));

    QString filepath = QFileDialog::getSaveFileName(this, "Xuất Dữ Liệu Keo (JSON)", default_fn, 
                                                    "JSON Files (*.json);;All Files (*.*)");
    if (!filepath.isEmpty()) {
        std::ofstream out(filepath.toStdString());
        if (out.is_open()) {
            out << path_set.to_json(&tpl).dump(2);
            GLUE_LOG_INFO("App", "Đã xuất dữ liệu keo JSON ra: " + filepath.toStdString());
            QMessageBox::information(this, "Xuất thành công", 
                QString("Đã xuất thành công %1 đường keo ra file JSON:\n%2")
                .arg(path_set.paths.size())
                .arg(filepath));
        } else {
            QMessageBox::critical(this, "Lỗi ghi file", "Không thể mở file để ghi dữ liệu.");
        }
    }
}

void MainWindow::onExportPathCsv() {
    auto path_set = cad_viewer_->get_current_glue_path_set();
    if (path_set.paths.empty()) {
        QMessageBox::warning(this, "Xuất Path CSV", "Chưa có đường keo nào được chọn.");
        return;
    }

    VisionTemplate tpl = generate_active_template();
    QString default_fn = QString("glue_paths_%1_%2.csv")
        .arg(QString::fromStdString(sidebar_panel_->job_name()))
        .arg(std_view_key(path_set.view));

    QString filepath = QFileDialog::getSaveFileName(this, "Xuất Bảng Tọa Độ Keo (CSV)", default_fn, 
                                                    "CSV Files (*.csv);;Text Files (*.txt);;All Files (*.*)");
    if (!filepath.isEmpty()) {
        std::ofstream out(filepath.toStdString());
        if (out.is_open()) {
            out << path_set.to_csv(&tpl);
            GLUE_LOG_INFO("App", "Đã xuất bảng tọa độ CSV ra: " + filepath.toStdString());
            QMessageBox::information(this, "Xuất thành công", 
                QString("Đã xuất thành công danh sách tọa độ ra file CSV:\n%1").arg(filepath));
        } else {
            QMessageBox::critical(this, "Lỗi ghi file", "Không thể mở file để ghi dữ liệu.");
        }
    }
}

void MainWindow::onExportTemplatePng() {
    VisionTemplate tpl = generate_active_template();
    if (tpl.model_image.empty()) {
        QMessageBox::warning(this, "Xuất Ảnh Template", "Chưa có dữ liệu chi tiết object để tạo template.");
        return;
    }

    QString default_fn = QString("template_%1_%2.png")
        .arg(QString::fromStdString(sidebar_panel_->job_name()))
        .arg(std_view_key(cad_viewer_->current_projection_view()));

    QString filepath = QFileDialog::getSaveFileName(this, "Xuất Ảnh Raster Template Cho Halcon (PNG)", default_fn, 
                                                    "PNG Image (*.png);;BMP Image (*.bmp);;All Files (*.*)");
    if (!filepath.isEmpty()) {
        if (cv::imwrite(filepath.toStdString(), tpl.model_image)) {
            GLUE_LOG_INFO("App", "Đã xuất ảnh raster template ra: " + filepath.toStdString());
            QMessageBox::information(this, "Xuất thành công", 
                QString("Đã xuất ảnh template toàn bộ chi tiết object (%1 × %2 px) ra:\n%3")
                .arg(tpl.width).arg(tpl.height).arg(filepath));
        } else {
            QMessageBox::critical(this, "Lỗi ghi ảnh", "Không thể ghi file ảnh raster.");
        }
    }
}

void MainWindow::onExportTemplateJson() {
    VisionTemplate tpl = generate_active_template();
    if (tpl.levels.empty()) {
        QMessageBox::warning(this, "Xuất Template Features", "Chưa có dữ liệu đặc trưng vision để xuất.");
        return;
    }

    QString default_fn = QString("template_features_%1_%2.json")
        .arg(QString::fromStdString(sidebar_panel_->job_name()))
        .arg(std_view_key(cad_viewer_->current_projection_view()));

    QString filepath = QFileDialog::getSaveFileName(this, "Xuất Đặc Trưng Huấn Luyện Template (JSON)", default_fn, 
                                                    "JSON Files (*.json);;All Files (*.*)");
    if (!filepath.isEmpty()) {
        std::ofstream out(filepath.toStdString());
        if (out.is_open()) {
            out << tpl.to_json().dump(2);
            GLUE_LOG_INFO("App", "Đã xuất đặc trưng template JSON ra: " + filepath.toStdString());
            QMessageBox::information(this, "Xuất thành công", 
                QString("Đã xuất đặc trưng pyramid (%1 tầng) ra file:\n%2")
                .arg(tpl.levels.size()).arg(filepath));
        } else {
            QMessageBox::critical(this, "Lỗi ghi file", "Không thể mở file để ghi dữ liệu.");
        }
    }
}

} // namespace glue
