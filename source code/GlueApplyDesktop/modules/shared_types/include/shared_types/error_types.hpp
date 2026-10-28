#pragma once

#include <stdexcept>
#include <string>

namespace glue {

class StepLoadError : public std::runtime_error {
public:
    explicit StepLoadError(const std::string& msg) : std::runtime_error("StepLoadError: " + msg) {}
};

class InvalidShapeError : public std::runtime_error {
public:
    explicit InvalidShapeError(const std::string& msg) : std::runtime_error("InvalidShapeError: " + msg) {}
};

class NonPlanarFaceError : public std::runtime_error {
public:
    explicit NonPlanarFaceError(const std::string& msg) : std::runtime_error("NonPlanarFaceError: " + msg) {}
};

class NoDispenseGeometryError : public std::runtime_error {
public:
    explicit NoDispenseGeometryError(const std::string& msg) : std::runtime_error("NoDispenseGeometryError: " + msg) {}
};

class VisionTemplateError : public std::runtime_error {
public:
    explicit VisionTemplateError(const std::string& msg) : std::runtime_error("VisionTemplateError: " + msg) {}
};

class MatchRejectedError : public std::runtime_error {
public:
    explicit MatchRejectedError(const std::string& msg) : std::runtime_error("MatchRejectedError: " + msg) {}
};

class InvalidTransformError : public std::runtime_error {
public:
    explicit InvalidTransformError(const std::string& msg) : std::runtime_error("InvalidTransformError: " + msg) {}
};

class WorkspaceViolationError : public std::runtime_error {
public:
    explicit WorkspaceViolationError(const std::string& msg) : std::runtime_error("WorkspaceViolationError: " + msg) {}
};

class InvalidMotionConfigError : public std::runtime_error {
public:
    explicit InvalidMotionConfigError(const std::string& msg) : std::runtime_error("InvalidMotionConfigError: " + msg) {}
};

class JobPackageError : public std::runtime_error {
public:
    explicit JobPackageError(const std::string& msg) : std::runtime_error("JobPackageError: " + msg) {}
};

} // namespace glue
