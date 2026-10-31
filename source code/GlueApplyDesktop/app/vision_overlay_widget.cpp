#include "vision_overlay_widget.hpp"
#include "shared_types/coordinate_transform.hpp"
#include <opencv2/imgproc.hpp>
#include <cmath>

namespace glue {

VisionOverlayWidget::VisionOverlayWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(400, 300);
}

void VisionOverlayWidget::set_camera_image(const cv::Mat& img) {
    camera_img_ = img.clone();
    update();
}

void VisionOverlayWidget::set_template(const VisionTemplate& tpl) {
    template_ = tpl;
    update();
}

void VisionOverlayWidget::set_match_result(const MatchResult& res) {
    match_result_ = res;
    update();
}

void VisionOverlayWidget::set_robot_paths(const std::vector<DispensePath>& paths_cad,
                                          const cv::Mat& H_cam_robot) {
    cad_paths_ = paths_cad;
    H_cam_robot_ = H_cam_robot.clone();
    update();
}

void VisionOverlayWidget::clear() {
    camera_img_.release();
    match_result_ = MatchResult();
    cad_paths_.clear();
    update();
}

QImage VisionOverlayWidget::mat_to_qimage(const cv::Mat& mat) const {
    if (mat.empty()) return QImage();

    if (mat.type() == CV_8UC1) {
        QImage qimg(mat.data, mat.cols, mat.rows, static_cast<int>(mat.step), QImage::Format_Grayscale8);
        return qimg.copy();
    } else if (mat.type() == CV_8UC3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
        QImage qimg(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step), QImage::Format_RGB888);
        return qimg.copy();
    }
    return QImage();
}

void VisionOverlayWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Background
    painter.fillRect(rect(), QColor(25, 28, 33));

    if (camera_img_.empty()) {
        painter.setPen(QColor(140, 145, 155));
        painter.setFont(QFont("Segoe UI", 12));
        painter.drawText(rect(), Qt::AlignCenter, "No camera or simulation image loaded.\nRun 'Simulation Mode' to generate workpiece image.");
        return;
    }

    QImage qimg = mat_to_qimage(camera_img_);
    if (qimg.isNull()) return;

    // Compute aspect-ratio scaling
    double scale_x = static_cast<double>(width()) / qimg.width();
    double scale_y = static_cast<double>(height()) / qimg.height();
    double scale = std::min(scale_x, scale_y);

    double display_w = qimg.width() * scale;
    double display_h = qimg.height() * scale;
    double offset_x = (width() - display_w) / 2.0;
    double offset_y = (height() - display_h) / 2.0;

    QRectF target_rect(offset_x, offset_y, display_w, display_h);
    painter.drawImage(target_rect, qimg);

    auto to_screen = [&](double u, double v) -> QPointF {
        return QPointF(offset_x + u * scale, offset_y + v * scale);
    };

    // Draw match overlays
    if (match_result_.valid) {
        double mu = match_result_.u_px;
        double mv = match_result_.v_px;
        double rad = match_result_.theta_deg * (PI / 180.0);
        double cos_t = std::cos(rad);
        double sin_t = std::sin(rad);

        // 1. Draw template features
        if (!template_.levels.empty()) {
            painter.setPen(QPen(QColor(0, 229, 255, 180), 1.5));
            for (const auto& f : template_.levels[0].features) {
                double rdx = cos_t * f.dx - sin_t * f.dy;
                double rdy = sin_t * f.dx + cos_t * f.dy;
                QPointF p = to_screen(mu + rdx, mv + rdy);
                painter.drawPoint(p);
            }
        }

        // 2. Draw match center crosshair & orientation vector
        QPointF screen_center = to_screen(mu, mv);
        painter.setPen(QPen(QColor(255, 214, 0), 2.0));
        painter.drawLine(screen_center.x() - 15, screen_center.y(), screen_center.x() + 15, screen_center.y());
        painter.drawLine(screen_center.x(), screen_center.y() - 15, screen_center.x(), screen_center.y() + 15);

        // Arrow indicating rotation
        double arrow_len = 45.0;
        QPointF arrow_end = screen_center + QPointF(std::cos(rad) * arrow_len, std::sin(rad) * arrow_len);
        painter.setPen(QPen(QColor(255, 61, 0), 2.5));
        painter.drawLine(screen_center, arrow_end);
        painter.setBrush(QColor(255, 61, 0));
        painter.drawEllipse(arrow_end, 3.5, 3.5);

        // 3. Draw dispensing path projected in camera coordinates
        painter.setPen(QPen(QColor(0, 230, 118), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        for (const auto& path : cad_paths_) {
            auto pts2d = path.to_polyline_2d();
            if (pts2d.size() < 2) continue;

            for (size_t i = 1; i < pts2d.size(); ++i) {
                Point2D c1 = CoordinateTransform::cad_local_to_camera_px(pts2d[i - 1], template_, match_result_);
                Point2D c2 = CoordinateTransform::cad_local_to_camera_px(pts2d[i], template_, match_result_);
                painter.drawLine(to_screen(c1.x, c1.y), to_screen(c2.x, c2.y));
            }

            // Start point marker
            if (!pts2d.empty()) {
                Point2D start_cam = CoordinateTransform::cad_local_to_camera_px(pts2d.front(), template_, match_result_);
                QPointF sc = to_screen(start_cam.x, start_cam.y);
                painter.setBrush(QColor(0, 230, 118));
                painter.drawEllipse(sc, 4.0, 4.0);
            }
        }
    }

    // 4. Draw HUD diagnostics overlay
    QRect hud_rect(15, 15, 270, 105);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(15, 18, 22, 220));
    painter.drawRoundedRect(hud_rect, 6, 6);

    painter.setPen(match_result_.valid ? QColor(0, 230, 118) : QColor(255, 82, 82));
    painter.setFont(QFont("Segoe UI", 10, QFont::Bold));
    painter.drawText(25, 38, match_result_.valid ? "VISION STATUS: VALID MATCH" : "VISION STATUS: REJECTED / NO MATCH");

    painter.setPen(QColor(220, 225, 235));
    painter.setFont(QFont("Consolas", 9));
    painter.drawText(25, 58, QString("Match Score: %1").arg(match_result_.score, 0, 'f', 4));
    painter.drawText(25, 75, QString("Pose: (u=%1, v=%2, theta=%3 deg)")
                                .arg(match_result_.u_px, 0, 'f', 1)
                                .arg(match_result_.v_px, 0, 'f', 1)
                                .arg(match_result_.theta_deg, 0, 'f', 1));
    painter.drawText(25, 92, QString("Time: %1 ms | Resolution: %2x%3")
                                .arg(match_result_.match_time_ms, 0, 'f', 1)
                                .arg(camera_img_.cols)
                                .arg(camera_img_.rows));
}

} // namespace glue

