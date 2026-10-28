#pragma once

#include "matching_pathplanning/detection/detector.hpp"

namespace glue::detection {

class ContourDetector : public IDetector {
public:
    ContourDetector();
    ~ContourDetector() override;

    common::Status initialize(const DetectorConfig& config) override;
    common::Status detect(std::span<const uint8_t> image_data,
                          int width,
                          int height,
                          int channels,
                          std::vector<common::DetectionResult>& results) override;

private:
    DetectorConfig config_{};
    bool initialized_{false};
};

} // namespace glue::detection
