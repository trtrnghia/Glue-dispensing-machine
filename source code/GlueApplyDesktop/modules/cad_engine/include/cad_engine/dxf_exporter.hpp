#pragma once

#include <string>
#include <vector>
#include "shared_types/geometry_types.hpp"
#include "shared_types/glue_path.hpp"
#include "shared_types/vision_types.hpp"

namespace glue {

/**
 * @brief High-precision AutoCAD DXF (R12 ASCII) exporter for MVTec Halcon XLD matching.
 * 
 * Generates standards-compliant DXF files containing:
 * - Workpiece 2D projected visible contours (circles, arcs, polylines) on layer "CAD_CONTOURS"
 * - Dispense glue paths on layer "GLUE_TRAJECTORY"
 * 
 * Compatible with Halcon's `read_contour_xld_dxf` operator for sub-pixel Shape-Based Matching.
 */
class DxfExporter {
public:
    /**
     * @brief Export contours in physical CAD millimeter coordinates (centered at CAD origin).
     * @param filepath Target .dxf file path.
     * @param body_contours 2D projected body contours (mm).
     * @param glue_paths Optional glue paths to include on separate layer (mm).
     * @return true on success, false on failure.
     */
    static bool export_dxf_mm(const std::string& filepath,
                              const std::vector<Polyline2D>& body_contours,
                              const std::vector<GluePath>& glue_paths = {});

    /**
     * @brief Export contours scaled to camera pixel coordinates (matching template image frame).
     * @param filepath Target .dxf file path.
     * @param body_contours 2D projected body contours (mm).
     * @param tpl Vision template providing pixel scale (k) and bounding box offset.
     * @param glue_paths Optional glue paths to include on separate layer.
     * @return true on success, false on failure.
     */
    static bool export_dxf_pixels(const std::string& filepath,
                                  const std::vector<Polyline2D>& body_contours,
                                  const VisionTemplate& tpl,
                                  const std::vector<GluePath>& glue_paths = {});

    /**
     * @brief Export glue paths only in physical millimeters (mm) on layer "GLUE_TRAJECTORY".
     * @param filepath Target .dxf file path.
     * @param glue_paths Dispense glue paths.
     * @return true on success, false on failure.
     */
    static bool export_glue_paths_dxf_mm(const std::string& filepath,
                                        const std::vector<GluePath>& glue_paths);

    /**
     * @brief Export glue paths only scaled to camera pixel coordinates.
     * @param filepath Target .dxf file path.
     * @param glue_paths Dispense glue paths.
     * @param tpl Vision template providing pixel scale and bounding box.
     * @return true on success, false on failure.
     */
    static bool export_glue_paths_dxf_pixels(const std::string& filepath,
                                            const std::vector<GluePath>& glue_paths,
                                            const VisionTemplate& tpl);

    /**
     * @brief Generate ready-to-run MVTec Halcon HDevelop project script (.hdev format).
     * @param job_name Name of the workpiece job.
     * @param dxf_filename Filename of the exported DXF file.
     * @param pixels_per_mm Vision scaling factor (px/mm).
     * @return Complete HDevelop script content.
     */
    static std::string generate_halcon_hdev_script(const std::string& job_name,
                                                   const std::string& dxf_filename,
                                                   double pixels_per_mm);

    /**
     * @brief Generate comprehensive integration guide for Halcon engineers (Markdown).
     * @param job_name Name of the workpiece job.
     * @param dxf_filename Filename of the exported DXF file.
     * @param pixels_per_mm Vision scaling factor.
     * @param tpl Vision template with metadata.
     * @return Complete Markdown documentation.
     */
    static std::string generate_halcon_guide_markdown(const std::string& job_name,
                                                      const std::string& dxf_filename,
                                                      double pixels_per_mm,
                                                      const VisionTemplate& tpl);
};

} // namespace glue
