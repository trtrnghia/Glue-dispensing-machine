#pragma once

#include "matching_pathplanning/common/types.hpp"
#include "matching_pathplanning/common/status.hpp"

#include <vector>
#include <memory>
#include <span>

namespace glue::detection {

struct DetectorConfig {
    double min_area{100.0};
    double max_area{1000000.0};
    double threshold_value{128.0};
    bool invert_binary{false};
};

class IDetector {
public:
    virtual ~IDetector() = default;

    virtual common::Status initialize(const DetectorConfig& config) = 0;
    virtual common::Status detect(std::span<const uint8_t> image_data,
                                  int width,
                                  int height,
                                  int channels,
                                  std::vector<common::DetectionResult>& results) = 0;
};

} // namespace glue::detection
