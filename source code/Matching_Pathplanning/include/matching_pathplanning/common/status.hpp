#pragma once

#include <string>
#include <string_view>

namespace glue::common {

enum class StatusCode {
    Ok = 0,
    InvalidInput,
    DetectionFailed,
    MatchingFailed,
    PlanningFailed,
    OutOfBounds,
    Timeout,
    UnknownError
};

struct Status {
    StatusCode code{StatusCode::Ok};
    std::string message{};

    [[nodiscard]] bool ok() const noexcept {
        return code == StatusCode::Ok;
    }

    static Status success() {
        return {StatusCode::Ok, "Success"};
    }

    static Status error(StatusCode code, std::string_view msg) {
        return {code, std::string(msg)};
    }
};

} // namespace glue::common
