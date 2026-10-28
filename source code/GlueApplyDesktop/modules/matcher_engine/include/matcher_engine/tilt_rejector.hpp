#pragma once

#include "shared_types/vision_types.hpp"
#include <string>

namespace glue {

enum class MatchSafetyStatus {
    Valid,
    InvalidScoreBelowThreshold,
    InvalidPoseOutOfBounds,
    InvalidNoFeatures
};

class TiltRejector {
public:
    explicit TiltRejector(double threshold = 0.82)
        : threshold_(threshold) {}

    void set_threshold(double t) { threshold_ = t; }
    double threshold() const { return threshold_; }

    // Evaluates whether match result is safe for robotic dispensing
    // Returns true if valid, false if rejected with diagnostic message
    bool evaluate(const MatchResult& result, 
                  int image_width, 
                  int image_height, 
                  std::string& diagnostic_message) const;

    MatchSafetyStatus classify(const MatchResult& result,
                               int image_width,
                               int image_height) const;

private:
    double threshold_ = 0.82;
};

} // namespace glue

