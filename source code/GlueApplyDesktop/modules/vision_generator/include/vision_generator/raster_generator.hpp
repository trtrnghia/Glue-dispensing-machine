#pragma once

#include "shared_types/geometry_types.hpp"
#include "shared_types/vision_types.hpp"
#include "shared_types/glue_path.hpp"
#include <vector>
#include <opencv2/core.hpp>

namespace glue {

class RasterGenerator {
public:
    explicit RasterGenerator(const VisionConfig& config = VisionConfig())
        : config_(config) {}

    void set_config(const VisionConfig& config) { config_ = config; }
    const VisionConfig& config() const { return config_; }

    // Generates template representing the COMPLETE workpiece object directly from CAD projection:
    // Solid surface facets are shaded in grayscale based on surface normals and depth,
    // overlaid with exact HLR boundary edges on a pure black background.
    VisionTemplate generate_object_template(const std::vector<Polyline2D>& body_contours,
                                            const std::vector<ProjectedFacet>& facets,
                                            const std::vector<GluePath>& glue_paths = {}) const;

    // Overload for backward-compatibility (infers solid closed loops or draws edge contours)
    VisionTemplate generate_object_template(const std::vector<Polyline2D>& body_contours,
                                            const std::vector<GluePath>& glue_paths = {}) const;

    // Legacy method for backward compatibility
    VisionTemplate generate_raster(const std::vector<ProjectedSegment>& segments) const;

private:
    VisionConfig config_;

    void compute_cad_bounds(const std::vector<ProjectedSegment>& segments,
                            double& xmin, double& xmax, double& ymin, double& ymax) const;

    void compute_bounds_from_polylines(const std::vector<Polyline2D>& body_contours,
                                       const std::vector<GluePath>& glue_paths,
                                       double& xmin, double& xmax, double& ymin, double& ymax) const;

    void compute_bounds_all(const std::vector<Polyline2D>& body_contours,
                            const std::vector<ProjectedFacet>& facets,
                            const std::vector<GluePath>& glue_paths,
                            double& xmin, double& xmax, double& ymin, double& ymax) const;
};

} // namespace glue
