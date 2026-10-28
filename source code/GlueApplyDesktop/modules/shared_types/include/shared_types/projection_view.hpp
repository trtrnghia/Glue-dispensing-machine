#pragma once

#include "working_face.hpp"
#include <array>

namespace glue {

// Six standard orthographic views. 2D coordinates of a view are
//   u = P · axis_x,  v = P · axis_y,  depth = P · normal   (origin = CAD world origin)
// so e.g. the Top view shows CAD (X, Y) directly. `normal` points towards the viewer.
enum class StdView : int { Front = 0, Back, Left, Right, Top, Bottom };

constexpr int kStdViewCount = 6;
constexpr std::array<StdView, kStdViewCount> kAllStdViews{
    StdView::Front, StdView::Back, StdView::Left, StdView::Right, StdView::Top, StdView::Bottom};

// FirstAngle = TCVN / ISO-E (Europe, Vietnam). ThirdAngle = ANSI (US).
enum class ProjectionConvention { FirstAngle, ThirdAngle };

inline const char* std_view_key(StdView v) {
    switch (v) {
        case StdView::Front:  return "front";
        case StdView::Back:   return "back";
        case StdView::Left:   return "left";
        case StdView::Right:  return "right";
        case StdView::Top:    return "top";
        case StdView::Bottom: return "bottom";
    }
    return "unknown";
}

// Vietnamese technical-drawing names
inline const char* std_view_name_vi(StdView v) {
    switch (v) {
        case StdView::Front:  return "Chiếu đứng";
        case StdView::Back:   return "Chiếu sau";
        case StdView::Left:   return "Chiếu cạnh trái";
        case StdView::Right:  return "Chiếu cạnh phải";
        case StdView::Top:    return "Chiếu bằng";
        case StdView::Bottom: return "Chiếu đáy";
    }
    return "?";
}

inline const char* std_view_name_en(StdView v) {
    switch (v) {
        case StdView::Front:  return "Front";
        case StdView::Back:   return "Back";
        case StdView::Left:   return "Left";
        case StdView::Right:  return "Right";
        case StdView::Top:    return "Top";
        case StdView::Bottom: return "Bottom";
    }
    return "?";
}

// Right-handed frame per view: axis_x × axis_y == normal (towards viewer).
inline WorkingFace std_view_frame(StdView v) {
    WorkingFace f;
    f.face_id = static_cast<int>(v);
    f.is_planar = true;
    f.area = 1.0;
    f.center = Point3D(0.0, 0.0, 0.0);
    switch (v) {
        case StdView::Front:  f.normal = {0, -1, 0}; f.axis_x = {1, 0, 0};  f.axis_y = {0, 0, 1};  break;
        case StdView::Back:   f.normal = {0, 1, 0};  f.axis_x = {-1, 0, 0}; f.axis_y = {0, 0, 1};  break;
        case StdView::Left:   f.normal = {-1, 0, 0}; f.axis_x = {0, -1, 0}; f.axis_y = {0, 0, 1};  break;
        case StdView::Right:  f.normal = {1, 0, 0};  f.axis_x = {0, 1, 0};  f.axis_y = {0, 0, 1};  break;
        case StdView::Top:    f.normal = {0, 0, 1};  f.axis_x = {1, 0, 0};  f.axis_y = {0, 1, 0};  break;
        case StdView::Bottom: f.normal = {0, 0, -1}; f.axis_x = {1, 0, 0};  f.axis_y = {0, -1, 0}; break;
    }
    return f;
}

struct SheetCell {
    int row = 0;
    int col = 0;
};

// Drawing-sheet layout on a 3 x 4 grid. Column widths: [dY, dX, dY, dX], row heights: [dY, dZ, dY].
inline SheetCell std_view_cell(StdView v, ProjectionConvention c) {
    const bool first = (c == ProjectionConvention::FirstAngle);
    switch (v) {
        case StdView::Front:  return {1, 1};
        case StdView::Back:   return {1, 3};
        case StdView::Top:    return first ? SheetCell{2, 1} : SheetCell{0, 1};
        case StdView::Bottom: return first ? SheetCell{0, 1} : SheetCell{2, 1};
        case StdView::Left:   return first ? SheetCell{1, 2} : SheetCell{1, 0};
        case StdView::Right:  return first ? SheetCell{1, 0} : SheetCell{1, 2};
    }
    return {1, 1};
}

} // namespace glue
