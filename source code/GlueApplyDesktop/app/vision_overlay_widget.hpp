#pragma once

#include <QWidget>
#include <QPainter>
#include <QImage>
#include <opencv2/core.hpp>
#include "shared_types/vision_types.hpp"
#include "shared_types/dispense_path.hpp"

namespace glue {

class VisionOverlayWidget : public QWidget {
    Q_OBJECT

public:
    explicit VisionOverlayWidget(QWidget* parent = nullptr);

    void set_camera_image(const cv::Mat& img);
    void set_template(const VisionTemplate& tpl);
    void set_match_result(const MatchResult& res);
    void set_robot_paths(const std::vector<DispensePath>& paths_cad,
                         const cv::Mat& H_cam_robot);

    void clear();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    cv::Mat camera_img_;
    VisionTemplate template_;
    MatchResult match_result_;
    std::vector<DispensePath> cad_paths_;
    cv::Mat H_cam_robot_;

    QImage mat_to_qimage(const cv::Mat& mat) const;
};

} // namespace glue

