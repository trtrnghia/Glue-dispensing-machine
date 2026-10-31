#include "vision_generator/raster_generator.hpp"
#include <opencv2/imgcodecs.hpp>
#include <iostream>

int main() {
    glue::VisionConfig config;
    config.pixels_per_mm = 5.0;
    config.padding_px = 30;
    config.line_thickness_px = 2;
    config.gaussian_sigma = 0.5;

    std::vector<double> radii = {40.0, 25.0, 12.0};
    std::vector<glue::Polyline2D> concentric;
    for (double r : radii) {
        glue::Polyline2D poly;
        for (int i = 0; i <= 64; ++i) {
            double angle = 2.0 * M_PI * i / 64;
            poly.push_back(glue::Point2D(r * std::cos(angle), r * std::sin(angle)));
        }
        concentric.push_back(poly);
    }

    glue::RasterGenerator raster_gen(config);
    glue::VisionTemplate tpl = raster_gen.generate_object_template(concentric);
    cv::imwrite("debug_tpl.png", tpl.model_image);
    std::cout << "Saved debug_tpl.png\n";
    return 0;
}
