#include "matching_pathplanning/matching_pathplanning.hpp"
#include <cassert>
#include <iostream>

int main() {
    std::cout << "[Tests] Running Matching_Pathplanning module unit tests...\n";

    glue::MatchingPathPlanningPipeline pipeline;
    glue::PipelineConfig config{};

    auto status = pipeline.initialize(config);
    assert(status.ok());
    assert(pipeline.detector() != nullptr);
    assert(pipeline.matcher() != nullptr);
    assert(pipeline.planner() != nullptr);

    std::cout << "[Tests] All basic unit tests passed.\n";
    return 0;
}
