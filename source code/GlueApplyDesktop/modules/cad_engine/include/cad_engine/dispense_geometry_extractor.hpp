#pragma once

#include "shared_types/geometry_types.hpp"
#include "shared_types/working_face.hpp"
#include "shared_types/dispense_path.hpp"
#include <TopoDS_Edge.hxx>
#include <TopoDS_Wire.hxx>
#include <vector>
#include <string>

namespace glue {

struct ExtractionOptions {
    double deflection_mm = 0.05;         // Max chordal deflection for curved sampling
    double connection_tolerance_mm = 0.05;// Max endpoint distance to join into continuous path
    bool convert_to_local_frame = true;  // If true, coordinates are relative to C_face (Z=0)
};

class DispenseGeometryExtractor {
public:
    explicit DispenseGeometryExtractor(const ExtractionOptions& options = ExtractionOptions())
        : options_(options) {}

    // Extract a single edge into a DispenseSegment
    DispenseSegment extract_edge(const TopoDS_Edge& edge, const WorkingFace& working_face) const;

    // Extract a set of planar edges into ordered continuous DispensePaths
    std::vector<DispensePath> extract_paths(const std::vector<TopoDS_Edge>& edges,
                                           const WorkingFace& working_face) const;

private:
    ExtractionOptions options_;

    // Chaining algorithm to link adjacent segments into minimal count of continuous paths
    std::vector<DispensePath> chain_segments(const std::vector<DispenseSegment>& segments) const;
};

} // namespace glue

