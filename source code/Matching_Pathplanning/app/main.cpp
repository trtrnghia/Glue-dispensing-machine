#include "matching_pathplanning/matching_pathplanning.hpp"
#include <iostream>
#include <vector>

int main() {
    std::cout << "[GLUE01] Initializing Matching, Detecting & Path Planning Module...\n";

    glue::MatchingPathPlanningPipeline pipeline;
    glue::PipelineConfig config{};

    auto status = pipeline.initialize(config);
    if (!status.ok()) {
        std::cerr << "Initialization error: " << status.message << "\n";
        return 1;
    }

    std::cout << "[GLUE01] Pipeline initialized successfully.\n";

    // Dummy test image buffer
    const int width = 640;
    const int height = 480;
    const int channels = 1;
    std::vector<uint8_t> dummy_image(width * height * channels, 0);

    glue::common::DispenseTrajectory trajectory;
    auto run_status = pipeline.run(dummy_image, width, height, channels, trajectory);

    std::cout << "[GLUE01] Run result: " << run_status.message << "\n";
    return 0;
}
