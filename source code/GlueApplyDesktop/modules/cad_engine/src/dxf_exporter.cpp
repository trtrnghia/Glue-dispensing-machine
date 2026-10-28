#include "cad_engine/dxf_exporter.hpp"
#include "shared_types/logger.hpp"

#include <fstream>
#include <iomanip>
#include <cmath>
#include <sstream>

namespace glue {

namespace {

struct CircleFit {
    bool is_circle = false;
    double cx = 0.0;
    double cy = 0.0;
    double r = 0.0;
};

CircleFit detect_circle(const Polyline2D& poly, double max_dev_tol = 0.05) {
    CircleFit fit;
    if (poly.size() < 8) return fit;

    // Check if loop is closed
    if (poly.front().distance_to(poly.back()) > 1.5) return fit;

    size_t n = poly.size() - 1; // exclude duplicated end point
    double sum_x = 0.0, sum_y = 0.0;
    for (size_t i = 0; i < n; ++i) {
        sum_x += poly[i].x;
        sum_y += poly[i].y;
    }
    double cx = sum_x / static_cast<double>(n);
    double cy = sum_y / static_cast<double>(n);

    double sum_r = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double dx = poly[i].x - cx;
        double dy = poly[i].y - cy;
        sum_r += std::sqrt(dx * dx + dy * dy);
    }
    double mean_r = sum_r / static_cast<double>(n);
    if (mean_r < 0.2) return fit; // too small

    double sum_sq_diff = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double dx = poly[i].x - cx;
        double dy = poly[i].y - cy;
        double diff = std::sqrt(dx * dx + dy * dy) - mean_r;
        sum_sq_diff += diff * diff;
    }
    double std_dev = std::sqrt(sum_sq_diff / static_cast<double>(n));

    if (std_dev <= max_dev_tol) {
        fit.is_circle = true;
        fit.cx = cx;
        fit.cy = cy;
        fit.r = mean_r;
    }
    return fit;
}

void write_dxf_header(std::ostream& out, bool has_cad_layer = true, bool has_glue_layer = false) {
    int layer_count = (has_cad_layer ? 1 : 0) + (has_glue_layer ? 1 : 0);
    out << "  0\nSECTION\n  2\nHEADER\n  9\n$ACADVER\n  1\nAC1009\n  0\nENDSEC\n";
    out << "  0\nSECTION\n  2\nTABLES\n  0\nTABLE\n  2\nLAYER\n 70\n" << layer_count << "\n";
    if (has_cad_layer) {
        // Layer CAD_CONTOURS (Color 7 = White)
        out << "  0\nLAYER\n  2\nCAD_CONTOURS\n 70\n0\n 62\n7\n  6\nCONTINUOUS\n";
    }
    if (has_glue_layer) {
        // Layer GLUE_TRAJECTORY (Color 3 = Green)
        out << "  0\nLAYER\n  2\nGLUE_TRAJECTORY\n 70\n0\n 62\n3\n  6\nCONTINUOUS\n";
    }
    out << "  0\nENDTAB\n  0\nENDSEC\n";
    out << "  0\nSECTION\n  2\nENTITIES\n";
}

void write_dxf_footer(std::ostream& out) {
    out << "  0\nENDSEC\n  0\nEOF\n";
}

void write_circle(std::ostream& out, const std::string& layer, double cx, double cy, double r) {
    out << "  0\nCIRCLE\n  8\n" << layer << "\n";
    out << " 10\n" << std::fixed << std::setprecision(5) << cx << "\n";
    out << " 20\n" << std::fixed << std::setprecision(5) << cy << "\n";
    out << " 30\n0.0\n";
    out << " 40\n" << std::fixed << std::setprecision(5) << r << "\n";
}

void write_polyline(std::ostream& out, const std::string& layer, const Polyline2D& poly, bool closed) {
    if (poly.size() < 2) return;
    out << "  0\nPOLYLINE\n  8\n" << layer << "\n";
    out << " 66\n1\n";
    out << " 70\n" << (closed ? 1 : 0) << "\n";
    out << " 10\n0.0\n 20\n0.0\n 30\n0.0\n";

    size_t count = closed && (poly.front().distance_to(poly.back()) < 1.0) ? poly.size() - 1 : poly.size();
    for (size_t i = 0; i < count; ++i) {
        out << "  0\nVERTEX\n  8\n" << layer << "\n";
        out << " 10\n" << std::fixed << std::setprecision(5) << poly[i].x << "\n";
        out << " 20\n" << std::fixed << std::setprecision(5) << poly[i].y << "\n";
        out << " 30\n0.0\n";
    }
    out << "  0\nSEQEND\n  8\n" << layer << "\n";
}

} // namespace

bool DxfExporter::export_dxf_mm(const std::string& filepath,
                                const std::vector<Polyline2D>& body_contours,
                                const std::vector<GluePath>& glue_paths) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        GLUE_LOG_ERROR("DxfExporter", "Không thể tạo file DXF tại: " + filepath);
        return false;
    }

    std::vector<char> io_buffer(65536);
    out.rdbuf()->pubsetbuf(io_buffer.data(), io_buffer.size());

    bool has_glue = !glue_paths.empty();
    write_dxf_header(out, true, has_glue);

    // 1. Export CAD object contours on layer "CAD_CONTOURS"
    for (const auto& poly : body_contours) {
        if (poly.size() < 2) continue;
        CircleFit c = detect_circle(poly, 0.05);
        if (c.is_circle) {
            write_circle(out, "CAD_CONTOURS", c.cx, c.cy, c.r);
        } else {
            bool is_closed = (poly.size() >= 3 && poly.front().distance_to(poly.back()) < 1.0);
            write_polyline(out, "CAD_CONTOURS", poly, is_closed);
        }
    }

    // 2. Export Glue Paths on layer "GLUE_TRAJECTORY" only if provided
    if (has_glue) {
        for (const auto& gp : glue_paths) {
            if (gp.points.size() < 2) continue;
            Polyline2D poly;
            poly.reserve(gp.points.size());
            for (const auto& pt : gp.points) {
                poly.emplace_back(pt.x, pt.y);
            }
            CircleFit c = detect_circle(poly, 0.05);
            if (c.is_circle) {
                write_circle(out, "GLUE_TRAJECTORY", c.cx, c.cy, c.r);
            } else {
                write_polyline(out, "GLUE_TRAJECTORY", poly, gp.closed);
            }
        }
    }

    write_dxf_footer(out);
    GLUE_LOG_INFO("DxfExporter", "Đã xuất file CAD DXF (mm) cho Halcon XLD: " + filepath);
    return true;
}

bool DxfExporter::export_dxf_pixels(const std::string& filepath,
                                    const std::vector<Polyline2D>& body_contours,
                                    const VisionTemplate& tpl,
                                    const std::vector<GluePath>& glue_paths) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        GLUE_LOG_ERROR("DxfExporter", "Không thể tạo file DXF pixels tại: " + filepath);
        return false;
    }

    std::vector<char> io_buffer(65536);
    out.rdbuf()->pubsetbuf(io_buffer.data(), io_buffer.size());

    bool has_glue = !glue_paths.empty();
    write_dxf_header(out, true, has_glue);

    double k = tpl.pixels_per_mm;
    double xmin = tpl.cad_min_x;
    double ymax = tpl.cad_max_y;
    int pad = tpl.padding_px;

    auto to_px = [&](const Point2D& p) -> Point2D {
        double u = (p.x - xmin) * k + pad;
        // In Halcon DXF import: y axis can be direct or flipped. We export standard image coordinate (u, v)
        double v = (ymax - p.y) * k + pad;
        return Point2D(u, v);
    };

    // 1. Export CAD object contours in pixel scale
    for (const auto& poly : body_contours) {
        if (poly.size() < 2) continue;
        Polyline2D poly_px;
        poly_px.reserve(poly.size());
        for (const auto& p : poly) {
            poly_px.push_back(to_px(p));
        }

        CircleFit c = detect_circle(poly_px, 0.5);
        if (c.is_circle) {
            write_circle(out, "CAD_CONTOURS", c.cx, c.cy, c.r);
        } else {
            bool is_closed = (poly.size() >= 3 && poly.front().distance_to(poly.back()) < 1.0);
            write_polyline(out, "CAD_CONTOURS", poly_px, is_closed);
        }
    }

    // 2. Export Glue Paths in pixel scale only if provided
    if (has_glue) {
        for (const auto& gp : glue_paths) {
            if (gp.points.size() < 2) continue;
            Polyline2D poly_px;
            poly_px.reserve(gp.points.size());
            for (const auto& pt : gp.points) {
                poly_px.push_back(to_px(Point2D(pt.x, pt.y)));
            }
            CircleFit c = detect_circle(poly_px, 0.5);
            if (c.is_circle) {
                write_circle(out, "GLUE_TRAJECTORY", c.cx, c.cy, c.r);
            } else {
                write_polyline(out, "GLUE_TRAJECTORY", poly_px, gp.closed);
            }
        }
    }

    write_dxf_footer(out);
    GLUE_LOG_INFO("DxfExporter", "Đã xuất file CAD DXF (pixels) cho Halcon XLD: " + filepath);
    return true;
}

bool DxfExporter::export_glue_paths_dxf_mm(const std::string& filepath,
                                           const std::vector<GluePath>& glue_paths) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        GLUE_LOG_ERROR("DxfExporter", "Không thể tạo file DXF đường keo tại: " + filepath);
        return false;
    }

    std::vector<char> io_buffer(65536);
    out.rdbuf()->pubsetbuf(io_buffer.data(), io_buffer.size());

    write_dxf_header(out, false, true);

    for (const auto& gp : glue_paths) {
        if (gp.points.size() < 2) continue;
        Polyline2D poly;
        poly.reserve(gp.points.size());
        for (const auto& pt : gp.points) {
            poly.emplace_back(pt.x, pt.y);
        }
        CircleFit c = detect_circle(poly, 0.05);
        if (c.is_circle) {
            write_circle(out, "GLUE_TRAJECTORY", c.cx, c.cy, c.r);
        } else {
            write_polyline(out, "GLUE_TRAJECTORY", poly, gp.closed);
        }
    }

    write_dxf_footer(out);
    GLUE_LOG_INFO("DxfExporter", "Đã xuất file DXF đường keo (mm): " + filepath);
    return true;
}

bool DxfExporter::export_glue_paths_dxf_pixels(const std::string& filepath,
                                               const std::vector<GluePath>& glue_paths,
                                               const VisionTemplate& tpl) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        GLUE_LOG_ERROR("DxfExporter", "Không thể tạo file DXF đường keo pixels tại: " + filepath);
        return false;
    }

    std::vector<char> io_buffer(65536);
    out.rdbuf()->pubsetbuf(io_buffer.data(), io_buffer.size());

    write_dxf_header(out, false, true);

    double k = tpl.pixels_per_mm;
    double xmin = tpl.cad_min_x;
    double ymax = tpl.cad_max_y;
    int pad = tpl.padding_px;

    auto to_px = [&](const Point2D& p) -> Point2D {
        double u = (p.x - xmin) * k + pad;
        double v = (ymax - p.y) * k + pad;
        return Point2D(u, v);
    };

    for (const auto& gp : glue_paths) {
        if (gp.points.size() < 2) continue;
        Polyline2D poly_px;
        poly_px.reserve(gp.points.size());
        for (const auto& pt : gp.points) {
            poly_px.push_back(to_px(Point2D(pt.x, pt.y)));
        }
        CircleFit c = detect_circle(poly_px, 0.5);
        if (c.is_circle) {
            write_circle(out, "GLUE_TRAJECTORY", c.cx, c.cy, c.r);
        } else {
            write_polyline(out, "GLUE_TRAJECTORY", poly_px, gp.closed);
        }
    }

    write_dxf_footer(out);
    GLUE_LOG_INFO("DxfExporter", "Đã xuất file DXF đường keo (pixels): " + filepath);
    return true;
}

std::string DxfExporter::generate_halcon_hdev_script(const std::string& job_name,
                                                     const std::string& dxf_filename,
                                                     double pixels_per_mm) {
    std::ostringstream ss;
    ss << "* =========================================================================\n"
       << "* MVTec HALCON HDevelop Script - Shape-Based Matching with CAD Models (XLD)\n"
       << "* Dự án: GlueApplyDesktop - Trình xuất dữ liệu robot bơm keo tự động\n"
       << "* Mã phôi: " << job_name << "\n"
       << "* File CAD Matching: " << dxf_filename << " (CHỈ CHỨA BIÊN DẠNG PHÔI, ĐÃ TÁCH BỎ ĐƯỜNG KEO)\n"
       << "* Tỷ lệ camera: " << std::fixed << std::setprecision(3) << pixels_per_mm << " px/mm\n"
       << "* =========================================================================\n\n"
       << "dev_close_window ()\n"
       << "dev_open_window (0, 0, 1024, 768, 'black', WindowHandle)\n"
       << "dev_set_draw ('margin')\n"
       << "dev_set_color ('yellow')\n"
       << "dev_set_line_width (2)\n\n"
       << "* 1. Đọc trực tiếp vector CAD từ file DXF vào XLD Contours (Chuẩn Sub-pixel)\n"
       << "* Lưu ý: File DXF này CHỈ chứa đường nét hình học phôi (CAD_CONTOURS), KHÔNG chứa đường đi keo!\n"
       << "read_contour_xld_dxf (CADContours, '" << dxf_filename << "', [], [], DxfStatus)\n\n"
       << "* 2. Tùy chọn: Chuyển đổi tọa độ mm sang pixel nếu file DXF ở đơn vị mm\n"
       << "* ScaleFactor := " << std::fixed << std::setprecision(3) << pixels_per_mm << "\n"
       << "* hom_mat2d_identity (HomMat2D)\n"
       << "* hom_mat2d_scale (HomMat2D, ScaleFactor, ScaleFactor, 0, 0, HomMat2DScale)\n"
       << "* affine_trans_contour_xld (CADContours, CADContours, HomMat2DScale)\n\n"
       << "* 3. Tạo Shape Model từ CAD Contours của phôi trần\n"
       << "* 'ignore_local_polarity' đảm bảo khớp chính xác trong mọi điều kiện ánh sáng nhà xưởng\n"
       << "create_shape_model_xld (CADContours, 'auto', -rad(180), rad(360), 'auto', 'auto', 'ignore_local_polarity', 5, ModelID)\n\n"
       << "* 4. Giả lập ảnh camera hoặc nạp ảnh chụp thực tế từ camera công nghiệp\n"
       << "* read_image (ImageCamera, 'camera_capture.png')\n"
       << "* find_shape_model (ImageCamera, ModelID, -rad(180), rad(360), 0.7, 1, 0.5, 'least_squares', 0, 0.9, Row, Column, Angle, Score)\n\n"
       << "* 5. Hiển thị kết quả tìm kiếm và truyền tọa độ sang Robot bơm keo\n"
       << "* if (|Score| > 0 and Score >= 0.80)\n"
       << "*     dev_display_shape_matching_results (ModelID, 'green', Row, Column, Angle, 1, 1, 0)\n"
       << "*     disp_message (WindowHandle, 'Match OK! Score: ' + Score, 'window', 12, 12, 'black', 'true')\n"
       << "*     \n"
       << "*     * Nạp đường keo DXF riêng biệt và biến đổi tọa độ theo vị trí phôi vừa tìm được:\n"
       << "*     * read_contour_xld_dxf (GlueContours, '" << job_name << "_glue_paths.dxf', [], [], DxfStatusGlue)\n"
       << "*     * vector_angle_to_rigid (0, 0, 0, Row, Column, Angle, HomMat2DRigid)\n"
       << "*     * affine_trans_contour_xld (GlueContours, GlueContoursTransformed, HomMat2DRigid)\n"
       << "*     * dev_set_color ('cyan')\n"
       << "*     * dev_display (GlueContoursTransformed)\n"
       << "* endif\n\n"
       << "* Giải phóng bộ nhớ model khi kết thúc\n"
       << "* clear_shape_model (ModelID)\n";
    return ss.str();
}

std::string DxfExporter::generate_halcon_guide_markdown(const std::string& job_name,
                                                        const std::string& dxf_filename,
                                                        double pixels_per_mm,
                                                        const VisionTemplate& tpl) {
    std::ostringstream ss;
    ss << "# HƯỚNG DẪN KỸ THUẬT: HALCON SHAPE-BASED MATCHING VỚI CAD VECTOR (XLD)\n\n"
       << "## 1. Tổng Quan\n"
       << "Gói dữ liệu này được xuất tự động từ phần mềm **GlueApplyDesktop** theo **Phương pháp CAD Matching chuẩn công nghiệp của MVTec Halcon**.\n\n"
       << "- **Mã phôi:** `" << job_name << "`\n"
       << "- **File CAD Vector:** `" << dxf_filename << "` (AutoCAD DXF R12 / XLD)\n"
       << "- **Độ phân giải thị giác:** `" << std::fixed << std::setprecision(2) << pixels_per_mm << " px/mm`\n"
       << "- **Kích thước vùng CAD:** `[" << tpl.cad_min_x << ", " << tpl.cad_max_x << "] × [" << tpl.cad_min_y << ", " << tpl.cad_max_y << "] mm`\n\n"
       << "---\n\n"
       << "## 2. Vì Sao Phương Pháp Này Đạt Độ Chính Xác Hoàn Hảo?\n"
       << "1. **Độ chính xác Sub-pixel (1/50 pixel):** Mô hình CAD được lưu dạng vector giải tích toán học (Circle, Arc, Polyline), không bị giới hạn bởi độ phân giải pixel hay răng cưa.\n"
       << "2. **Không có hiện tượng cạnh kép (Double-edge):** Không qua bước raster hóa tạo nét vẽ trắng đè lên xám.\n"
       << "3. **Bất biến trước ánh sáng:** Sử dụng tham số `ignore_local_polarity`, thuật toán chỉ tìm kiếm đường biên cơ học của phôi mà không phụ thuộc vào hướng bóng đổ hay cường độ đèn LED.\n\n"
       << "---\n\n"
       << "## 3. Mã Nguồn Halcon HDevelop Mẫu (Chỉ 4 Dòng Lệnh)\n\n"
       << "```halcon\n"
       << "* Bước 1: Nạp file DXF trực tiếp vào Halcon XLD Contours\n"
       << "read_contour_xld_dxf (CADContours, '" << dxf_filename << "', [], [], DxfStatus)\n\n"
       << "* Bước 2: Tạo Shape Model từ CAD XLD\n"
       << "create_shape_model_xld (CADContours, 'auto', -rad(180), rad(360), 'auto', 'auto', 'ignore_local_polarity', 5, ModelID)\n\n"
       << "* Bước 3: Tìm kiếm phôi trên ảnh Camera\n"
       << "find_shape_model (ImageCamera, ModelID, -rad(180), rad(360), 0.70, 1, 0.5, 'least_squares', 0, 0.9, Row, Column, Angle, Score)\n\n"
       << "* Bước 4: Hiển thị kết quả\n"
       << "dev_display_shape_matching_results (ModelID, 'green', Row, Column, Angle, 1, 1, 0)\n"
       << "```\n\n"
       << "---\n\n"
       << "## 4. Chuyển Đổi Tọa Độ Cho Robot Bơm Keo\n"
       << "Sau khi Halcon tìm được vị trí phôi `(Row, Column, Angle)`:\n"
       << "1. Sử dụng ma trận biến đổi afin 2D `hom_mat2d_identity`, `hom_mat2d_rotate`, `hom_mat2d_translate`.\n"
       << "2. Nạp file `glue_paths.json` hoặc `glue_paths.csv` được xuất kèm.\n"
       << "3. Biến đổi từng điểm tọa độ $(X_{\\text{cad}}, Y_{\\text{cad}})$ sang tọa độ làm việc thực tế của Robot.\n";
    return ss.str();
}

} // namespace glue
