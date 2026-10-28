#include <QApplication>
#include <QStyleFactory>
#include "main_window.hpp"
#include "shared_types/logger.hpp"
#include <filesystem>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("3D STEP Dispensing Viewer & Vision-Guided Dispenser");
    app.setOrganizationName("Antigravity Robotics");

    // Fusion base style
    app.setStyle(QStyleFactory::create("Fusion"));

    // Industrial Precision Dark Theme Stylesheet (UI/UX Pro Max)
    app.setStyleSheet(R"(
        QMainWindow {
            background-color: #0B0F19;
            color: #F8FAFC;
        }
        QWidget {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif;
            font-size: 12px;
        }
        QScrollBar:vertical {
            border: none;
            background: #0B0F19;
            width: 8px;
            margin: 0px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical {
            background: #334155;
            min-height: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical:hover {
            background: #475569;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            border: none;
            background: #0B0F19;
            height: 8px;
            margin: 0px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal {
            background: #334155;
            min-width: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #475569;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        QToolTip {
            background-color: #1E293B;
            color: #F8FAFC;
            border: 1px solid #38BDF8;
            border-radius: 5px;
            padding: 6px 10px;
            font-size: 11px;
            font-weight: 500;
        }
        QMenuBar {
            background-color: #0F172A;
            color: #E2E8F0;
            border-bottom: 1px solid #1E293B;
            padding: 2px 6px;
            font-size: 12px;
        }
        QMenuBar::item {
            background: transparent;
            padding: 4px 8px;
            border-radius: 4px;
        }
        QMenuBar::item:selected {
            background-color: #1E293B;
            color: #38BDF8;
        }
        QMenu {
            background-color: #0F172A;
            color: #E2E8F0;
            border: 1px solid #334155;
            border-radius: 6px;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #1E293B;
            color: #38BDF8;
        }
        QMenu::separator {
            height: 1px;
            background-color: #1E293B;
            margin: 4px 6px;
        }
        QToolBar {
            background-color: #0F172A;
            border-bottom: 1px solid #1E293B;
            spacing: 6px;
            padding: 5px 8px;
        }
        QToolBar::separator {
            width: 1px;
            background-color: #334155;
            margin: 4px 8px;
        }
        QToolButton {
            background-color: #1E293B;
            border: 1px solid #334155;
            border-radius: 5px;
            color: #F1F5F9;
            padding: 5px 10px;
            font-size: 12px;
            font-weight: 500;
        }
        QToolButton:hover {
            background-color: #334155;
            border-color: #38BDF8;
            color: #FFFFFF;
        }
        QToolButton:pressed {
            background-color: #0284C7;
            border-color: #38BDF8;
            color: #FFFFFF;
        }
        QToolButton:checked {
            background-color: #0369A1;
            border-color: #38BDF8;
            color: #FFFFFF;
            font-weight: bold;
        }
        QTabWidget::pane {
            border: 1px solid #334155;
            background-color: #0B0F19;
            border-radius: 6px;
        }
        QTabBar::tab {
            background-color: #111827;
            color: #94A3B8;
            border: 1px solid #334155;
            border-bottom: none;
            padding: 6px 14px;
            font-weight: 600;
            font-size: 11px;
            border-top-left-radius: 5px;
            border-top-right-radius: 5px;
            margin-right: 2px;
        }
        QTabBar::tab:selected {
            background-color: #0B0F19;
            color: #38BDF8;
            border-top: 2px solid #38BDF8;
        }
        QTabBar::tab:hover:!selected {
            background-color: #1E293B;
            color: #F1F5F9;
        }
        QGroupBox {
            border: 1px solid #334155;
            border-radius: 8px;
            margin-top: 14px;
            padding-top: 14px;
            padding-left: 8px;
            padding-right: 8px;
            padding-bottom: 8px;
            font-weight: bold;
            color: #38BDF8;
            background-color: #111827;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 12px;
            padding: 3px 10px;
            background-color: #1E293B;
            border: 1px solid #334155;
            border-radius: 5px;
            color: #38BDF8;
            font-size: 11px;
            font-weight: bold;
        }
        QPushButton {
            background-color: #1E293B;
            border: 1px solid #334155;
            border-radius: 5px;
            color: #F1F5F9;
            padding: 6px 12px;
            font-size: 12px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: #334155;
            border-color: #38BDF8;
            color: #FFFFFF;
        }
        QPushButton:pressed {
            background-color: #0284C7;
            border-color: #38BDF8;
            color: #FFFFFF;
        }
        QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox {
            background-color: #0B0F19;
            border: 1px solid #334155;
            border-radius: 5px;
            color: #F8FAFC;
            padding: 5px 8px;
            font-size: 12px;
        }
        QLineEdit:focus, QComboBox:focus, QDoubleSpinBox:focus, QSpinBox:focus {
            border: 1px solid #38BDF8;
            background-color: #0F172A;
        }
        QComboBox QAbstractItemView {
            background-color: #0F172A;
            color: #F8FAFC;
            selection-background-color: #0284C7;
            selection-color: #FFFFFF;
            border: 1px solid #38BDF8;
            border-radius: 5px;
            padding: 2px;
        }
        QStatusBar {
            background-color: #0B0F19;
            border-top: 1px solid #1E293B;
        }
        QSplitter::handle {
            background-color: #1E293B;
            width: 5px;
        }
        QSplitter::handle:hover {
            background-color: #38BDF8;
        }
        QTextEdit {
            background-color: #0B0F19;
            color: #E2E8F0;
            border: 1px solid #334155;
            border-radius: 5px;
        }
        QDockWidget {
            color: #E2E8F0;
            titlebar-close-icon: url(close.png);
            titlebar-normal-icon: url(float.png);
        }
        QDockWidget::title {
            background: #0F172A;
            padding: 6px;
            border-bottom: 1px solid #1E293B;
            font-weight: bold;
            color: #94A3B8;
        }
    )");

    glue::MainWindow window;
    window.show();

    // Auto-load sample STEP if provided or if resources/TOP_LID.step exists
    std::string step_to_load;
    if (argc > 1) {
        step_to_load = argv[1];
    } else {
        std::vector<std::string> defaults = {
            "resources/TOP_LID.step",
            "../resources/TOP_LID.step",
            "G:/My Drive/Project/GLUE01/source code/GlueApplyDesktop/resources/TOP_LID.step"
        };
        for (const auto& d : defaults) {
            if (std::filesystem::exists(d)) {
                step_to_load = d;
                break;
            }
        }
    }

    if (!step_to_load.empty() && std::filesystem::exists(step_to_load)) {
        window.load_step_file(step_to_load);
    }

    return app.exec();
}

