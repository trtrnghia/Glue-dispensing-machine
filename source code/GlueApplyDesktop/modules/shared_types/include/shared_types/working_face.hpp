#pragma once

#include "geometry_types.hpp"
#include <string>

namespace glue {

struct WorkingFace {
    int face_id = -1;
    bool is_planar = false;
    double area = 0.0;

    Point3D center{0.0, 0.0, 0.0};       // C_face: Local coordinate origin O_local
    Vector3D normal{0.0, 0.0, 1.0};     // Z_local: Face outward normal
    Vector3D axis_x{1.0, 0.0, 0.0};     // X_local: Deterministic in-plane axis
    Vector3D axis_y{0.0, 1.0, 0.0};     // Y_local: Z_local x X_local

    Point2D project_to_local(const Point3D& pt_world) const {
        Vector3D diff(center, pt_world);
        double lx = diff.dot(axis_x);
        double ly = diff.dot(axis_y);
        return {lx, ly};
    }

    double distance_to_plane(const Point3D& pt_world) const {
        Vector3D diff(center, pt_world);
        return diff.dot(normal);
    }

    Point3D unproject_to_world(const Point2D& pt_local) const {
        Point3D p = center;
        p = p + (axis_x * pt_local.x);
        p = p + (axis_y * pt_local.y);
        return p;
    }
};

} // namespace glue
