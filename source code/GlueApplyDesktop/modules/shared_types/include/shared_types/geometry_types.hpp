#pragma once

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

namespace glue {

constexpr double DEFAULT_TOLERANCE_MM = 1e-4;
constexpr double PI = 3.14159265358979323846;

struct Point2D {
    double x = 0.0;
    double y = 0.0;

    constexpr Point2D() = default;
    constexpr Point2D(double x_, double y_) : x(x_), y(y_) {}

    double distance_to(const Point2D& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        return std::sqrt(dx * dx + dy * dy);
    }

    Point2D operator+(const Point2D& o) const { return {x + o.x, y + o.y}; }
    Point2D operator-(const Point2D& o) const { return {x - o.x, y - o.y}; }
    Point2D operator*(double s) const { return {x * s, y * s}; }

    bool approx_equals(const Point2D& o, double tol = DEFAULT_TOLERANCE_MM) const {
        return std::abs(x - o.x) <= tol && std::abs(y - o.y) <= tol;
    }
};

using Polyline2D = std::vector<Point2D>;

struct Vector3D;

struct Point3D {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    constexpr Point3D() = default;
    constexpr Point3D(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}

    double distance_to(const Point3D& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    Point3D operator+(const Point3D& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Point3D operator-(const Point3D& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Point3D operator*(double s) const { return {x * s, y * s, z * s}; }

    bool approx_equals(const Point3D& o, double tol = DEFAULT_TOLERANCE_MM) const {
        return std::abs(x - o.x) <= tol && std::abs(y - o.y) <= tol && std::abs(z - o.z) <= tol;
    }

    bool is_valid() const {
        return !std::isnan(x) && !std::isnan(y) && !std::isnan(z) &&
               !std::isinf(x) && !std::isinf(y) && !std::isinf(z);
    }
};

struct Vector3D {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    constexpr Vector3D() = default;
    constexpr Vector3D(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
    Vector3D(const Point3D& from, const Point3D& to) 
        : x(to.x - from.x), y(to.y - from.y), z(to.z - from.z) {}

    double length() const {
        return std::sqrt(x * x + y * y + z * z);
    }

    Vector3D normalized() const {
        double l = length();
        if (l < 1e-12) return {0.0, 0.0, 0.0};
        return {x / l, y / l, z / l};
    }

    double dot(const Vector3D& o) const {
        return x * o.x + y * o.y + z * o.z;
    }

    Vector3D cross(const Vector3D& o) const {
        return {
            y * o.z - z * o.y,
            z * o.x - x * o.z,
            x * o.y - y * o.x
        };
    }

    Vector3D operator*(double s) const { return {x * s, y * s, z * s}; }
    Vector3D operator+(const Vector3D& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vector3D operator-(const Vector3D& o) const { return {x - o.x, y - o.y, z - o.z}; }
};

inline Point3D operator+(const Point3D& p, const Vector3D& v) {
    return {p.x + v.x, p.y + v.y, p.z + v.z};
}

enum class SegmentType {
    Line,
    Arc,
    Circle,
    BSplineSampled
};

inline std::string segment_type_to_string(SegmentType type) {
    switch (type) {
        case SegmentType::Line: return "Line";
        case SegmentType::Arc: return "Arc";
        case SegmentType::Circle: return "Circle";
        case SegmentType::BSplineSampled: return "BSplineSampled";
        default: return "Unknown";
    }
}

struct DispenseSegment {
    SegmentType type = SegmentType::Line;
    Point3D start;
    Point3D end;
    std::vector<Point3D> samples;

    double length_mm() const {
        if (samples.size() >= 2) {
            double total = 0.0;
            for (size_t i = 1; i < samples.size(); ++i) {
                total += samples[i - 1].distance_to(samples[i]);
            }
            return total;
        }
        return start.distance_to(end);
    }
};

enum class EdgeVisibility {
    Visible,
    Hidden,
    Silhouette,
    Boundary
};

struct ProjectedSegment {
    Point2D start;
    Point2D end;
    std::vector<Point2D> samples;
    EdgeVisibility visibility = EdgeVisibility::Visible;
    SegmentType type = SegmentType::Line;

    double length_mm() const {
        if (samples.size() >= 2) {
            double total = 0.0;
            for (size_t i = 1; i < samples.size(); ++i) {
                total += samples[i - 1].distance_to(samples[i]);
            }
            return total;
        }
        return start.distance_to(end);
    }
};

// 2D projected facet directly from STEP face mesh for grayscale solid shading
struct ProjectedFacet {
    Point2D p1;
    Point2D p2;
    Point2D p3;
    double depth = 0.0;     // distance along view normal for depth sorting
    double cos_theta = 1.0; // normal dot view_dir for lighting/brightness (0.0 to 1.0)
};

} // namespace glue
