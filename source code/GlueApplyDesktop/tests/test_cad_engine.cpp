#include <gtest/gtest.h>
#include "cad_engine/step_reader.hpp"
#include "cad_engine/face_picker.hpp"
#include "cad_engine/spatial_filter.hpp"
#include "cad_engine/dispense_geometry_extractor.hpp"
#include "cad_engine/hlr_projector.hpp"
#include "cad_engine/view_projector.hpp"
#include "cad_engine/dxf_exporter.hpp"
#include "shared_types/glue_path.hpp"
#include "shared_types/error_types.hpp"
#include <filesystem>

namespace fs = std::filesystem;

class CadEngineTest : public ::testing::Test {
protected:
    std::string sample_step_path;

    void SetUp() override {
        std::vector<std::string> candidates = {
            "resources/TOP_LID.step",
            "../resources/TOP_LID.step",
            "../../resources/TOP_LID.step",
            "G:/My Drive/Project/GLUE01/source code/GlueApplyDesktop/resources/TOP_LID.step",
            "G:/My Drive/Project/GLUE01/Cad/Electrical cabinet/TOP_LID.step"
        };
        for (const auto& p : candidates) {
            if (fs::exists(p)) {
                sample_step_path = fs::canonical(p).string();
                break;
            }
        }
        ASSERT_FALSE(sample_step_path.empty()) << "Could not locate sample STEP file TOP_LID.step";
    }
};

TEST_F(CadEngineTest, LoadStepFileSuccess) {
    glue::StepReader reader;
    EXPECT_NO_THROW({
        bool ok = reader.load_file(sample_step_path);
        EXPECT_TRUE(ok);
    });

    const auto& info = reader.info();
    EXPECT_GT(info.face_count, 0u);
    EXPECT_GT(info.edge_count, 0u);
    EXPECT_FALSE(reader.shape().IsNull());
}

TEST_F(CadEngineTest, LoadNonExistentStepThrows) {
    glue::StepReader reader;
    EXPECT_THROW(reader.load_file("non_existent_file.step"), glue::StepLoadError);
}

TEST_F(CadEngineTest, PlanarFaceDetectionAndAxes) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    bool found_planar = false;
    for (size_t i = 0; i < reader.faces().size(); ++i) {
        const auto& face = reader.get_face(i);
        if (glue::FacePicker::is_planar(face)) {
            glue::WorkingFace wf = glue::FacePicker::extract_working_face(face, static_cast<int>(i));
            EXPECT_TRUE(wf.is_planar);
            EXPECT_GT(wf.area, 0.0);

            EXPECT_NEAR(wf.normal.length(), 1.0, 1e-4);
            EXPECT_NEAR(wf.axis_x.dot(wf.axis_y), 0.0, 1e-4);
            EXPECT_NEAR(wf.axis_x.dot(wf.normal), 0.0, 1e-4);
            EXPECT_NEAR(wf.axis_y.dot(wf.normal), 0.0, 1e-4);

            glue::Point2D local_c = wf.project_to_local(wf.center);
            EXPECT_NEAR(local_c.x, 0.0, 1e-4);
            EXPECT_NEAR(local_c.y, 0.0, 1e-4);

            glue::Point3D unproj_c = wf.unproject_to_world(local_c);
            EXPECT_NEAR(unproj_c.x, wf.center.x, 1e-3);
            EXPECT_NEAR(unproj_c.y, wf.center.y, 1e-3);
            EXPECT_NEAR(unproj_c.z, wf.center.z, 1e-3);

            found_planar = true;
            break;
        }
    }
    EXPECT_TRUE(found_planar);
}

TEST_F(CadEngineTest, SpatialFilterAndGeometryExtraction) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    glue::WorkingFace wf;
    bool found = false;
    for (size_t i = 0; i < reader.faces().size(); ++i) {
        if (glue::FacePicker::is_planar(reader.get_face(i))) {
            wf = glue::FacePicker::extract_working_face(reader.get_face(i), static_cast<int>(i));
            found = true;
            break;
        }
    }
    ASSERT_TRUE(found);

    glue::SpatialFilter filter(0.05);
    glue::SpatialFilterDiagnostics diag;
    std::vector<TopoDS_Edge> on_plane_edges = filter.filter_shape(reader.shape(), wf, diag);

    EXPECT_GT(diag.total_edges_checked, 0u);
    EXPECT_GT(on_plane_edges.size(), 0u);
    EXPECT_EQ(diag.accepted_edges_count, on_plane_edges.size());

    glue::DispenseGeometryExtractor extractor;
    std::vector<glue::DispensePath> paths = extractor.extract_paths(on_plane_edges, wf);

    EXPECT_FALSE(paths.empty());
    double total_len = 0.0;
    for (const auto& p : paths) {
        EXPECT_GT(p.total_length_mm(), 0.0);
        total_len += p.total_length_mm();
    }
    EXPECT_GT(total_len, 1.0);
}

TEST_F(CadEngineTest, HlrProjection) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    glue::WorkingFace wf;
    for (size_t i = 0; i < reader.faces().size(); ++i) {
        if (glue::FacePicker::is_planar(reader.get_face(i))) {
            wf = glue::FacePicker::extract_working_face(reader.get_face(i), static_cast<int>(i));
            break;
        }
    }

    glue::HlrProjector projector;
    glue::HlrResult hlr_res = projector.project(reader.shape(), wf);

    EXPECT_FALSE(hlr_res.visible_segments.empty());
    auto all_proj = hlr_res.all_visible_and_silhouette();
    EXPECT_FALSE(all_proj.empty());
}

TEST_F(CadEngineTest, BodyCenterCalculation) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    glue::Point3D center = reader.compute_body_center();
    const auto& info = reader.info();

    // Body center must lie strictly inside the bounding box
    EXPECT_GE(center.x, info.bbox_min.x - 1e-3);
    EXPECT_LE(center.x, info.bbox_max.x + 1e-3);
    EXPECT_GE(center.y, info.bbox_min.y - 1e-3);
    EXPECT_LE(center.y, info.bbox_max.y + 1e-3);
    EXPECT_GE(center.z, info.bbox_min.z - 1e-3);
    EXPECT_LE(center.z, info.bbox_max.z + 1e-3);

    EXPECT_NEAR(reader.body_center().x, center.x, 1e-4);
    EXPECT_NEAR(reader.body_center().y, center.y, 1e-4);
    EXPECT_NEAR(reader.body_center().z, center.z, 1e-4);
}

TEST_F(CadEngineTest, RotateAroundBodyCenter) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    glue::Point3D original_center = reader.compute_body_center();
    EXPECT_FALSE(reader.is_transformed());

    // 1. Rotate 90 degrees around Z axis passing through body center
    reader.rotate_around_body_center(glue::Vector3D(0.0, 0.0, 1.0), 90.0);
    EXPECT_TRUE(reader.is_transformed());

    // Center of mass must remain stationary under rotation about itself!
    glue::Point3D rotated_center = reader.compute_body_center();
    EXPECT_NEAR(rotated_center.x, original_center.x, 1e-2);
    EXPECT_NEAR(rotated_center.y, original_center.y, 1e-2);
    EXPECT_NEAR(rotated_center.z, original_center.z, 1e-2);

    // Entity count must remain invariant
    EXPECT_EQ(reader.faces().size(), reader.info().face_count);
    EXPECT_EQ(reader.edges().size(), reader.info().edge_count);

    // 2. Rotate additional 270 degrees (total 360 deg)
    reader.rotate_around_body_center(glue::Vector3D(0.0, 0.0, 1.0), 270.0);
    glue::Point3D full_rot_center = reader.compute_body_center();
    EXPECT_NEAR(full_rot_center.x, original_center.x, 1e-2);
    EXPECT_NEAR(full_rot_center.y, original_center.y, 1e-2);
    EXPECT_NEAR(full_rot_center.z, original_center.z, 1e-2);

    // 3. Reset orientation
    reader.reset_orientation();
    EXPECT_FALSE(reader.is_transformed());
    glue::Point3D reset_center = reader.compute_body_center();
    EXPECT_NEAR(reset_center.x, original_center.x, 1e-4);
    EXPECT_NEAR(reset_center.y, original_center.y, 1e-4);
    EXPECT_NEAR(reset_center.z, original_center.z, 1e-4);
}

TEST_F(CadEngineTest, UnbodiedCurvesAndBodyEdgesClassification) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    EXPECT_EQ(reader.info().edge_count, reader.edges().size());
    EXPECT_EQ(reader.info().body_edge_count, reader.body_edges().size());
    EXPECT_EQ(reader.info().unbodied_curve_count, reader.unbodied_curves().size());
    EXPECT_EQ(reader.edges().size(), reader.body_edges().size() + reader.unbodied_curves().size());

    EXPECT_GT(reader.body_edges().size(), 0u);
    for (size_t i = 0; i < std::min<size_t>(5, reader.body_edges().size()); ++i) {
        EXPECT_TRUE(reader.is_body_edge(reader.body_edges()[i]));
        EXPECT_FALSE(reader.is_unbodied_curve(reader.body_edges()[i]));
    }
}

TEST_F(CadEngineTest, OrthographicViewsAndBodyProjection) {
    glue::StepReader reader;
    ASSERT_TRUE(reader.load_file(sample_step_path));

    glue::ProjectionOptions opt;
    opt.compute_hidden = true;

    for (glue::StdView v : glue::kAllStdViews) {
        glue::Point2D bmin, bmax;
        glue::ViewProjector::projected_bounds(reader.info().bbox_min, reader.info().bbox_max, v, bmin, bmax);
        EXPECT_LT(bmin.x, bmax.x);
        EXPECT_LT(bmin.y, bmax.y);

        auto proj = glue::ViewProjector::project_body(reader.body_shape(), v, opt);
        EXPECT_FALSE(proj.visible.empty());

        double hlr_min_x = 1e9, hlr_max_x = -1e9, hlr_min_y = 1e9, hlr_max_y = -1e9;
        for (const auto& poly : proj.visible) {
            for (const auto& pt : poly) {
                hlr_min_x = std::min(hlr_min_x, pt.x);
                hlr_max_x = std::max(hlr_max_x, pt.x);
                hlr_min_y = std::min(hlr_min_y, pt.y);
                hlr_max_y = std::max(hlr_max_y, pt.y);
            }
        }

        EXPECT_NEAR(hlr_min_x, bmin.x, 1.0);
        EXPECT_NEAR(hlr_max_x, bmax.x, 1.0);
        EXPECT_NEAR(hlr_min_y, bmin.y, 1.0);
        EXPECT_NEAR(hlr_max_y, bmax.y, 1.0);
    }


}

TEST_F(CadEngineTest, GluePathMetricComputation) {
    // 1. Closed CCW rectangle: (0,0) -> (100,0) -> (100,50) -> (0,50) -> (0,0)
    glue::GluePath rect;
    rect.id = "rect_1";
    rect.closed = true;
    rect.points = {
        {0.0, 0.0}, {100.0, 0.0}, {100.0, 50.0}, {0.0, 50.0}, {0.0, 0.0}
    };
    rect.compute_metrics();

    EXPECT_NEAR(rect.length_mm, 300.0, 1e-3);
    EXPECT_NEAR(rect.center.x, 50.0, 1e-3);
    EXPECT_NEAR(rect.center.y, 25.0, 1e-3);
    EXPECT_EQ(rect.winding, glue::Winding::CCW);
    EXPECT_NEAR(rect.start_tangent_deg, 0.0, 1e-3); // starts moving along +X

    // 2. Open line: (0,0) -> (30,40)
    glue::GluePath line;
    line.id = "line_1";
    line.closed = false;
    line.points = {{0.0, 0.0}, {30.0, 40.0}};
    line.compute_metrics();

    EXPECT_NEAR(line.length_mm, 50.0, 1e-3);
    EXPECT_NEAR(line.center.x, 15.0, 1e-3);
    EXPECT_NEAR(line.center.y, 20.0, 1e-3);
    EXPECT_EQ(line.winding, glue::Winding::Open);
    EXPECT_NEAR(line.start_tangent_deg, std::atan2(40.0, 30.0) * 180.0 / glue::PI, 1e-3);

    // 3. GluePathSet JSON serialization
    glue::GluePathSet path_set;
    path_set.view = glue::StdView::Top;
    path_set.depth_mm = 91.0;
    path_set.paths = {rect, line};

    auto j = path_set.to_json();
    EXPECT_EQ(j["format"], "glue_paths/v1");
    EXPECT_EQ(j["view"]["name"], "top");
    EXPECT_EQ(j["paths"].size(), 2u);
    EXPECT_EQ(j["paths"][0]["closed"], true);
    EXPECT_NEAR(j["paths"][0]["center"][0].get<double>(), 50.0, 1e-2);

    std::string csv = path_set.to_csv();
    EXPECT_FALSE(csv.empty());
    EXPECT_NE(csv.find("rect_1"), std::string::npos);
}

TEST_F(CadEngineTest, DxfExporterHalconXldCompliance) {
    // 1. Create a circular contour and a rectangular contour
    const int circle_pts = 64;
    glue::Polyline2D circle;
    circle.reserve(circle_pts + 1);
    for (int i = 0; i <= circle_pts; ++i) {
        double a = (static_cast<double>(i) / circle_pts) * 2.0 * glue::PI;
        circle.emplace_back(25.0 * std::cos(a), 25.0 * std::sin(a));
    }

    glue::Polyline2D rect = {
        {-20.0, -15.0}, {20.0, -15.0}, {20.0, 15.0}, {-20.0, 15.0}, {-20.0, -15.0}
    };

    std::vector<glue::Polyline2D> contours = {circle, rect};

    // 2. Create sample glue path
    glue::GluePath gp;
    gp.id = "glue_circle";
    gp.closed = true;
    gp.points = circle;

    // 3. Export pure matching template DXF (without glue paths)
    std::string temp_matching_dxf = (fs::temp_directory_path() / "test_halcon_matching.dxf").string();
    bool ok_matching = glue::DxfExporter::export_dxf_mm(temp_matching_dxf, contours);
    EXPECT_TRUE(ok_matching);
    EXPECT_TRUE(fs::exists(temp_matching_dxf));

    {
        std::ifstream in(temp_matching_dxf);
        ASSERT_TRUE(in.is_open());
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        EXPECT_NE(content.find("CAD_CONTOURS"), std::string::npos);
        EXPECT_EQ(content.find("GLUE_TRAJECTORY"), std::string::npos); // MUST NOT have glue paths!
        EXPECT_NE(content.find("EOF"), std::string::npos);
    }

    // 4. Export separate glue paths DXF
    std::string temp_glue_dxf = (fs::temp_directory_path() / "test_glue_paths.dxf").string();
    bool ok_glue = glue::DxfExporter::export_glue_paths_dxf_mm(temp_glue_dxf, {gp});
    EXPECT_TRUE(ok_glue);
    EXPECT_TRUE(fs::exists(temp_glue_dxf));

    {
        std::ifstream in(temp_glue_dxf);
        ASSERT_TRUE(in.is_open());
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        EXPECT_EQ(content.find("CAD_CONTOURS"), std::string::npos); // MUST NOT have CAD contours!
        EXPECT_NE(content.find("GLUE_TRAJECTORY"), std::string::npos);
        EXPECT_NE(content.find("EOF"), std::string::npos);
    }

    // 5. Test Halcon HDevelop script generator
    std::string script = glue::DxfExporter::generate_halcon_hdev_script("test_job", "test_halcon_matching.dxf", 5.0);
    EXPECT_FALSE(script.empty());
    EXPECT_NE(script.find("read_contour_xld_dxf"), std::string::npos);
    EXPECT_NE(script.find("create_shape_model_xld"), std::string::npos);
    EXPECT_NE(script.find("find_shape_model"), std::string::npos);

    // Clean up
    std::error_code ec;
    fs::remove(temp_matching_dxf, ec);
    fs::remove(temp_glue_dxf, ec);
}

