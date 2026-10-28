#include "matching_pathplanning/detection/contour_detector.hpp"

namespace glue::detection {

ContourDetector::ContourDetector() = default;
ContourDetector::~ContourDetector() = default;

common::Status ContourDetector::initialize(const DetectorConfig& config) {
    config_ = config;
    initialized_ = true;
    return common::Status::success();
}

common::Status ContourDetector::detect(std::span<const uint8_t> /*image_data*/,
                                      int /*width*/,
                                      int /*height*/,
                                      int /*channels*/,
                                      std::vector<common::DetectionResult>& /*results*/) {
    if (!initialized_) {
        return common::Status::error(common::StatusCode::InvalidInput, "Detector not initialized");
    }
    // Algorithm skeleton: Workpiece contour / threshold segmentation
    return common::Status::success();
}

} // namespace glue::detection
