#pragma once

#include "shared_types/geometry_types.hpp"
#include "shared_types/working_face.hpp"
#include <TopoDS_Shape.hxx>
#include <vector>

namespace glue {

struct HlrResult {
    std::vector<ProjectedSegment> visible_segments;
    std::vector<ProjectedSegment> hidden_segments;
    std::vector<ProjectedSegment> silhouette_segments;

    std::vector<ProjectedSegment> all_visible_and_silhouette() const {
        std::vector<ProjectedSegment> result = visible_segments;
        result.insert(result.end(), silhouette_segments.begin(), silhouette_segments.end());
        return result;
    }
};

class HlrProjector {
public:
    HlrProjector() = default;

    // Run HLR projection looking down -Z_local towards the working face
    HlrResult project(const TopoDS_Shape& shape, const WorkingFace& working_face) const;

private:
    std::vector<ProjectedSegment> extract_projected_edges(const TopoDS_Shape& compound_shape,
                                                          const WorkingFace& working_face,
                                                          EdgeVisibility visibility) const;
};

} // namespace glue

