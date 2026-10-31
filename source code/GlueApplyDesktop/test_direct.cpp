#define _USE_MATH_DEFINES
#include <cmath>
#include "vision_generator/raster_generator.hpp"
#include <iostream>

int main() {
    glue::VisionConfig config;
    config.pixels_per_mm = 5.0;
    config.padding_px = 30;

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
    auto tpl = raster_gen.generate_object_template(concentric);

    int count_nonzero = cv::countNonZero(tpl.model_image);
    std::cout << "Non-zero pixels in model_image: " << count_nonzero << " out of " << (tpl.width * tpl.height) << "\n";
    return 0;
}
