#include "matcher_engine/tilt_rejector.hpp"
#include "shared_types/logger.hpp"
#include <iomanip>
#include <sstream>

namespace glue {

MatchSafetyStatus TiltRejector::classify(const MatchResult& result,
                                         int image_width,
                                         int image_height) const {
    if (!result.valid) {
        return MatchSafetyStatus::InvalidNoFeatures;
    }

    if (result.score < threshold_) {
        return MatchSafetyStatus::InvalidScoreBelowThreshold;
    }

    // Check if pose center is inside image frame with a safe margin
    const double margin = 5.0;
    if (result.u_px < margin || result.u_px > (image_width - margin) ||
        result.v_px < margin || result.v_px > (image_height - margin)) {
        return MatchSafetyStatus::InvalidPoseOutOfBounds;
    }

    return MatchSafetyStatus::Valid;
}

bool TiltRejector::evaluate(const MatchResult& result,
                            int image_width,
                            int image_height,
                            std::string& diagnostic_message) const {
    MatchSafetyStatus status = classify(result, image_width, image_height);

    std::stringstream ss;
    switch (status) {
        case MatchSafetyStatus::Valid:
            ss << "VALID_MATCH: Workpiece pose confirmed (score " 
               << std::fixed << std::setprecision(4) << result.score 
               << " >= threshold " << threshold_ << ")";
            diagnostic_message = ss.str();
            GLUE_LOG_INFO("TiltRejector", diagnostic_message);
            return true;

        case MatchSafetyStatus::InvalidScoreBelowThreshold:
            ss << "INVALID_MATCH: Workpiece rejected. Score " 
               << std::fixed << std::setprecision(4) << result.score 
               << " < safety threshold " << threshold_ 
               << " (Part may be tilted out-of-plane, occluded, or mismatched)";
            diagnostic_message = ss.str();
            GLUE_LOG_WARN("TiltRejector", diagnostic_message);
            return false;

        case MatchSafetyStatus::InvalidPoseOutOfBounds:
            ss << "INVALID_MATCH: Workpiece pose (" << result.u_px << ", " << result.v_px 
               << ") is out of valid camera field bounds (" << image_width << "x" << image_height << ")";
            diagnostic_message = ss.str();
            GLUE_LOG_WARN("TiltRejector", diagnostic_message);
            return false;

        case MatchSafetyStatus::InvalidNoFeatures:
        default:
            diagnostic_message = "INVALID_MATCH: Matcher failed to produce a valid candidate";
            GLUE_LOG_WARN("TiltRejector", diagnostic_message);
            return false;
    }
}

} // namespace glue

