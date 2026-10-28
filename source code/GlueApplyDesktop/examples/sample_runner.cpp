#include "cad_engine/step_reader.hpp"
#include "cad_engine/view_projector.hpp"
#include "cad_engine/dxf_exporter.hpp"
#include "vision_generator/raster_generator.hpp"
#include "vision_generator/template_trainer.hpp"
#include "shared_types/logger.hpp"

#include <iostream>
#include <filesystem>
#include <fstream>
#include <opencv2/imgcodecs.hpp>

int main(int argc, char* argv[]) {
    std::string step_file = "resources/TOP_LID.step";
    std::string out_dir = "examples/sample_job_package";
    glue::StdView view = glue::StdView::Top;

    if (argc > 1) step_file = argv[1];
    if (argc > 2) out_dir = argv[2];

    std::cout << "========================================================\n";
    std::cout << " GlueApply CLI: STEP Object Template & Path Exporter\n";
    std::cout << "========================================================\n";
    std::cout << "Input CAD STEP : " << step_file << "\n";
    std::cout << "Output Dir     : " << out_dir << "\n";

    if (!std::filesystem::exists(step_file)) {
        std::cerr << "Error: File does not exist: " << step_file << "\n";
        return 1;
    }

    try {
        std::filesystem::create_directories(out_dir);

        glue::StepReader reader;
        if (!reader.load_file(step_file)) {
            std::cerr << "Error: Failed to load STEP file.\n";
            return 1;
        }

        std::cout << "Model Info:\n";
        std::cout << "  - Solids: " << reader.info().solid_count << "\n";
        std::cout << "  - Faces : " << reader.info().face_count << "\n";
        std::cout << "  - Edges : " << reader.info().edge_count 
                  << " (Body edges: " << reader.info().body_edge_count 
                  << ", 2D Sketch curves: " << reader.info().unbodied_curve_count << ")\n";

        // 1. Project complete 3D body onto selected view (Top View)
        glue::ProjectionOptions opt;
        opt.compute_hidden = false;
        opt.deflection_mm = 0.05;

        auto body_proj = glue::ViewProjector::project_body(reader.body_shape(), view, opt);
        std::cout << "Extracted " << body_proj.visible.size() << " visible object body contours for Top view ("
                  << body_proj.elapsed_ms << " ms).\n";

        // 2. Project 2D sketch curves for paths
        glue::GluePathSet path_set;
        path_set.view = view;
        path_set.source_file = "TOP_LID";

        if (!reader.unbodied_curves().empty()) {
            auto curves_3d = glue::ViewProjector::sample_curves(reader.unbodied_curves());
            auto contours = glue::ViewProjector::project_sketches(curves_3d, view);
            for (size_t i = 0; i < contours.size(); ++i) {
                if (contours[i].points.empty()) continue;
                glue::GluePath gp;
                gp.id = "path_" + std::to_string(i + 1);
                gp.closed = contours[i].closed;
                gp.points = contours[i].points;
                gp.compute_metrics();
                path_set.paths.push_back(gp);
            }
        }

        // 3. Generate high-contrast raster template of FULL OBJECT
        glue::VisionConfig vcfg;
        vcfg.pixels_per_mm = 5.0;
        vcfg.padding_px = 40;
        vcfg.line_thickness_px = 2;

        glue::RasterGenerator raster_gen(vcfg);
        glue::VisionTemplate tpl = raster_gen.generate_object_template(body_proj.visible, body_proj.facets, path_set.paths);

        // 4. Train pyramid features for Halcon Shape Matching
        glue::TemplateTrainer trainer;
        trainer.train(tpl);

        std::filesystem::path base_path = std::filesystem::path(out_dir) / "TOP_LID_top";

        // Write template model image (for Halcon create_shape_model)
        std::string png_model = base_path.string() + "_template_model.png";
        cv::imwrite(png_model, tpl.model_image);
        std::cout << "Saved: " << png_model << " (" << tpl.width << "x" << tpl.height << " px)\n";

        // Write template preview with glue paths
        std::string png_prev = base_path.string() + "_template_preview.png";
        if (!tpl.preview_image.empty()) {
            cv::imwrite(png_prev, tpl.preview_image);
            std::cout << "Saved: " << png_prev << "\n";
        }

        // Write template features JSON
        std::string json_feats = base_path.string() + "_template_features.json";
        {
            std::ofstream out(json_feats);
            out << tpl.to_json().dump(2);
            std::cout << "Saved: " << json_feats << "\n";
        }

        // Write glue paths JSON (with template coordinates)
        std::string json_paths = base_path.string() + "_glue_paths.json";
        {
            std::ofstream out(json_paths);
            out << path_set.to_json(&tpl).dump(2);
            std::cout << "Saved: " << json_paths << "\n";
        }

        // Write glue paths CSV
        std::string csv_paths = base_path.string() + "_glue_paths.csv";
        {
            std::ofstream out(csv_paths);
            out << path_set.to_csv(&tpl);
            std::cout << "Saved: " << csv_paths << "\n";
        }

        // Write CAD Vector DXF in mm (for Halcon create_shape_model_xld) - ONLY workpiece contours
        std::string dxf_mm = base_path.string() + "_template_model.dxf";
        glue::DxfExporter::export_dxf_mm(dxf_mm, body_proj.visible);
        std::cout << "Saved: " << dxf_mm << " (CAD Vector for Halcon XLD - Workpiece contours only)\n";

        // Write CAD Vector DXF in pixel coordinates - ONLY workpiece contours
        std::string dxf_px = base_path.string() + "_template_model_px.dxf";
        glue::DxfExporter::export_dxf_pixels(dxf_px, body_proj.visible, tpl);
        std::cout << "Saved: " << dxf_px << " (CAD Vector in camera pixels - Workpiece contours only)\n";

        // Write separate Glue Paths DXF
        std::string dxf_glue = base_path.string() + "_glue_paths.dxf";
        glue::DxfExporter::export_glue_paths_dxf_mm(dxf_glue, path_set.paths);
        std::cout << "Saved: " << dxf_glue << " (Glue trajectory DXF)\n";

        // Write Halcon HDevelop project script (.hdev)
        std::string hdev_script = base_path.string() + "_halcon_shape_matching_xld.hdev";
        {
            std::ofstream out(hdev_script);
            out << glue::DxfExporter::generate_halcon_hdev_script("TOP_LID", "TOP_LID_top_template_model.dxf", tpl.pixels_per_mm);
            std::cout << "Saved: " << hdev_script << " (MVTec Halcon HDevelop project)\n";
        }

        // Write Halcon integration guide (Markdown)
        std::string md_guide = base_path.string() + "_halcon_matching_guide.md";
        {
            std::ofstream out(md_guide);
            out << glue::DxfExporter::generate_halcon_guide_markdown("TOP_LID", "TOP_LID_top_template_model.dxf", tpl.pixels_per_mm, tpl);
            std::cout << "Saved: " << md_guide << " (Halcon integration guide)\n";
        }

        std::cout << "SUCCESS: Full object template and Halcon XLD package exported successfully!\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }
}
