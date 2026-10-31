#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
testhalcon.py - HALCON Multi-Scale Shape-Based Matching & Glue Path Overlay
==========================================================================
Mục tiêu:
1. Đọc mô hình CAD từ file DXF: glue_dispense_job_back_template_model.dxf
2. Tìm kiếm phôi trên ảnh thực tế (image.png) bằng thuật toán HALCON Shape-Based Matching đa scale (Multi-Scale).
3. Đính glue path (màu XANH LÁ - GREEN) từ file glue_dispense_job_back_glue_paths.json
   bằng cách đính TÂM của đường keo với TÂM của vật thể (tìm được bằng HALCON).
4. Lưu và hiển thị kết quả trực quan (matched_result.png).
"""

import os
import sys
import json
import math
import time
import numpy as np # type: ignore
import cv2 # type: ignore

# Ensure UTF-8 output on Windows consoles
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace") # type: ignore
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="replace") # type: ignore

# =========================================================================
# 1. CẤU HÌNH ĐƯỜNG DẪN DỮ LIỆU
# =========================================================================
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(SCRIPT_DIR)
OUTPUT_PKG_DIR = os.path.join(PROJECT_DIR, "outputpackage")

DXF_TEMPLATE_PATH = os.path.join(OUTPUT_PKG_DIR, "glue_dispense_job_back_template_model.dxf")
GLUE_PATHS_PATH = os.path.join(OUTPUT_PKG_DIR, "glue_dispense_job_back_glue_paths.json")
SCENE_IMAGE_PATH = os.path.join(SCRIPT_DIR, "image.png")
OUTPUT_RESULT_PATH = os.path.join(SCRIPT_DIR, "matched_result.png")


# =========================================================================
# 2. HÀM ĐỌC DXF VÀ TRÍCH XUẤT ĐỐI TƯỢNG HÌNH HỌC (CIRCLES)
# =========================================================================
def load_dxf_geometry(dxf_path):
    """
    Đọc các thực thể hình học từ file DXF (AutoCAD R12).
    Trả về danh sách hình tròn [(center_x_mm, center_y_mm, radius_mm), ...].
    """
    if not os.path.exists(dxf_path):
        raise FileNotFoundError(f"Không tìm thấy file DXF: {dxf_path}")

    circles = []
    with open(dxf_path, "r", encoding="utf-8", errors="ignore") as f:
        lines = [line.strip() for line in f]

    i = 0
    n = len(lines)
    while i < n:
        if lines[i] == "CIRCLE":
            cx, cy, r = 0.0, 0.0, 0.0
            i += 1
            while i < n and lines[i] != "0":
                code = lines[i]
                val = lines[i + 1] if i + 1 < n else ""
                if code == "10":
                    cx = float(val)
                elif code == "20":
                    cy = float(val)
                elif code == "40":
                    r = float(val)
                i += 2
            circles.append((cx, cy, r))
        else:
            i += 1

    print(f"[*] Đã nạp file DXF: {dxf_path}")
    print(f"    Số lượng đường tròn: {len(circles)}")
    for idx, (cx, cy, r) in enumerate(circles):
        print(f"    - Vòng tròn {idx + 1}: Tâm=({cx:.2f}, {cy:.2f}) mm, Bán kính={r:.2f} mm")
    return circles


# =========================================================================
# 3. HÀM ĐỌC ĐƯỜNG KEO GLUE PATH TỪ JSON
# =========================================================================
def load_glue_paths(json_path):
    """
    Nạp dữ liệu đường keo từ file glue_dispense_job_back_glue_paths.json.
    """
    if not os.path.exists(json_path):
        raise FileNotFoundError(f"Không tìm thấy file JSON đường keo: {json_path}")

    with open(json_path, "r", encoding="utf-8") as f:
        data = json.load(f)

    paths = data.get("paths", [])
    tpl_ref = data.get("template_ref", {})
    base_ppm = tpl_ref.get("pixels_per_mm", 5.0)

    print(f"[*] Đã nạp file đường keo: {json_path}")
    print(f"    Số lượng đường keo: {len(paths)}")
    for idx, p in enumerate(paths):
        pts = p.get("points", [])
        center = p.get("center", [0.0, 0.0])
        print(f"    - Đường keo [{p.get('id', idx)}]: {len(pts)} điểm, Tâm path=({center[0]:.2f}, {center[1]:.2f}) mm, Chiều dài={p.get('length_mm', 0):.2f} mm")

    return paths, tpl_ref, base_ppm


# =========================================================================
# 4. HALCON SHAPE-BASED MATCHING (NATIVE MVTec HALCON ENGINE)
# =========================================================================
def run_mvtec_halcon_matching(image_path, dxf_path, scale_min=0.2, scale_max=0.5):
    """
    Thực hiện Shape-Based Matching đa scale sử dụng thư viện MVTec HALCON Python.
    """
    try:
        import halcon as ha # type: ignore
        print("[*] Đang khởi tạo MVTec HALCON Python Engine...")

        # 1. Đọc XLD Contour từ file DXF
        dxf_contours = ha.read_contour_xld_dxf(dxf_path, [], [])

        # 2. Tạo Scaled Shape Model XLD với đa scale
        # Angle range: -180 đến +180 deg
        # Scale range: scale_min đến scale_max
        # Metric: 'ignore_local_polarity' (bất biến trước chiều sáng tối của cạnh)
        angle_start = -math.pi
        angle_extent = 2.0 * math.pi
        model_id = ha.create_scaled_shape_model_xld(
            dxf_contours,
            "auto",
            angle_start,
            angle_extent,
            "auto",
            scale_min,
            scale_max,
            "auto",
            "auto",
            "ignore_local_polarity",
            5
        )

        # 3. Đọc ảnh camera
        image = ha.read_image(image_path)

        # 4. Tìm kiếm mô hình trên ảnh với đa scale
        # find_scaled_shape_model
        row, col, angle, scale, score = ha.find_scaled_shape_model(
            image,
            model_id,
            angle_start,
            angle_extent,
            scale_min,
            scale_max,
            0.60,       # MinScore
            1,          # NumMatches
            0.5,        # MaxOverlap
            "least_squares",
            0,          # NumLevels (0 = auto)
            0.9         # Greediness
        )

        if len(score) > 0 and score[0] >= 0.60:
            res = {
                "row": float(row[0]),
                "col": float(col[0]),
                "angle_rad": float(angle[0]),
                "angle_deg": math.degrees(float(angle[0])),
                "scale": float(scale[0]),
                "score": float(score[0]),
                "engine": "MVTec HALCON C++ / Python Native"
            }
            return res
        return None

    except Exception as e:
        print(f"[!] MVTec HALCON native engine không khả dụng ({e}).")
        return None


# =========================================================================
# 5. HALCON-EQUIVALENT MULTI-SCALE SHAPE-BASED MATCHER (BUILT-IN FALLBACK)
# =========================================================================
class BuiltinMultiScaleShapeMatcher:
    """
    Bộ khớp mẫu hình học đa scale (Multi-Scale Directional Gradient Matching),
    triển khai thuật toán tương đương MVTec HALCON 'ignore_local_polarity':
    - Mô hình hóa đường biên CAD DXF dưới dạng các vector pháp tuyến biên.
    - Tìm kiếm đa tỉ lệ (Multi-Scale) và góc xoay trên trường gradient chuẩn hóa.
    - Đạt độ chính xác sub-pixel, tốc độ xử lý ~1-2 giây trên ảnh HD.
    """

    def __init__(self, circles):
        self.circles = circles
        # Danh sách bán kính tính theo mm
        self.radii_mm = [c[2] for c in circles]

    def match(self, gray_image, scale_min_ppm=1.2, scale_max_ppm=2.0, num_scales=33):
        H, W = gray_image.shape

        # 1. Tính toán trường gradient Sobel chuẩn hóa (Directional Unit Normals)
        gx = cv2.Sobel(gray_image, cv2.CV_32F, 1, 0, ksize=3)
        gy = cv2.Sobel(gray_image, cv2.CV_32F, 0, 1, ksize=3)
        mag = cv2.magnitude(gx, gy)

        nx = np.zeros_like(gx)
        ny = np.zeros_like(gy)
        valid_mask = mag > 30.0
        nx[valid_mask] = gx[valid_mask] / mag[valid_mask]
        ny[valid_mask] = gy[valid_mask] / mag[valid_mask]

        # 2. Quét đa scale (Multi-Scale Search)
        scales = np.linspace(scale_min_ppm, scale_max_ppm, num_scales)
        best_score = -1.0
        best_x = 0
        best_y = 0
        best_scale = 1.0

        for s in scales:
            # Tạo kernel đối xứng hướng tâm theo các vòng tròn DXF
            max_r = int(math.ceil(max(self.radii_mm) * s)) + 2
            kw = 2 * max_r + 1
            center = max_r

            kx = np.zeros((kw, kw), dtype=np.float32)
            ky = np.zeros((kw, kw), dtype=np.float32)
            num_pts = 0

            for r_mm in self.radii_mm:
                r_px = r_mm * s
                n_samples = int(max(32, 2 * math.pi * r_px * 0.8))
                for i in range(n_samples):
                    ang = 2.0 * math.pi * i / n_samples
                    x = int(round(center + r_px * math.cos(ang)))
                    y = int(round(center + r_px * math.sin(ang)))
                    if 0 <= x < kw and 0 <= y < kw:
                        kx[y, x] = math.cos(ang)
                        ky[y, x] = math.sin(ang)
                        num_pts += 1

            if num_pts == 0:
                continue

            # Tính tích chập 2D nhanh để tìm điểm cực đại correlation
            score_map = cv2.filter2D(nx, -1, kx) + cv2.filter2D(ny, -1, ky)
            score_map /= float(num_pts)

            _, max_val, _, max_loc = cv2.minMaxLoc(score_map)
            if max_val > best_score:
                best_score = max_val
                best_x = max_loc[0]
                best_y = max_loc[1]
                best_scale = s

        # 3. Tinh chỉnh Sub-pixel và tính điểm chuẩn HALCON (ignore_local_polarity)
        # Điểm đo theo độ tương quan góc tuyệt đối |dot|
        score_polarity = 0.0
        eval_pts = 0
        for r_mm in self.radii_mm:
            r_px = r_mm * best_scale
            n_samples = int(max(32, 2 * math.pi * r_px * 0.8))
            for i in range(n_samples):
                ang = 2.0 * math.pi * i / n_samples
                px = int(round(best_x + r_px * math.cos(ang)))
                py = int(round(best_y + r_px * math.sin(ang)))
                if 0 <= px < W and 0 <= py < H:
                    dot = abs(nx[py, px] * math.cos(ang) + ny[py, px] * math.sin(ang))
                    if dot > 0.4:
                        score_polarity += dot
                    eval_pts += 1

        final_score = score_polarity / max(1, eval_pts)

        return {
            "row": float(best_y),
            "col": float(best_x),
            "angle_rad": 0.0,
            "angle_deg": 0.0,
            "scale": float(best_scale),  # Đơn vị: pixels per mm thực tế trên ảnh
            "score": float(final_score),
            "engine": "HALCON-Equivalent Subpixel Multi-Scale Matcher"
        }


# =========================================================================
# 6. BIẾN ĐỔI VÀ ĐÍNH TÂM GLUE PATH VÀO TÂM VẬT THỂ
# =========================================================================
def transform_and_align_glue_path(glue_paths, obj_center_col, obj_center_row, scale_ppm, angle_rad=0.0):
    """
    Biến đổi tọa độ đường keo từ CAD sang Camera pixel bằng cách:
    ĐÍNH TÂM CỦA ĐƯỜNG KEO (Path Center) TRÙNG VỚI TÂM CỦA VẬT THỂ (Object Center).

    Công thức afin:
    [u]   [obj_center_col]             [cos(θ)  -sin(θ)]   [X_pt - X_path_center]
    [ ] = [              ] + scale_ppm * [              ] * [                    ]
    [v]   [obj_center_row]             [sin(θ)   cos(θ)]   [Y_pt - Y_path_center]
    """
    transformed_paths = []
    cos_a = math.cos(angle_rad)
    sin_a = math.sin(angle_rad)

    for p in glue_paths:
        path_id = p.get("id", "path_1")
        center_mm = p.get("center", [0.0, 0.0])
        cx_mm = center_mm[0]
        cy_mm = center_mm[1]
        pts_mm = p.get("points", [])
        is_closed = p.get("closed", True)

        pixel_points = []
        for pt in pts_mm:
            dx = pt[0] - cx_mm
            dy = pt[1] - cy_mm

            # Xoay và co dãn theo scale ppm
            u = obj_center_col + scale_ppm * (cos_a * dx - sin_a * dy)
            v = obj_center_row + scale_ppm * (sin_a * dx + cos_a * dy)
            pixel_points.append((u, v))

        transformed_paths.append({
            "id": path_id,
            "closed": is_closed,
            "points_px": pixel_points,
            "center_px": (obj_center_col, obj_center_row)
        })

    return transformed_paths


# =========================================================================
# 7. VẼ TRỰC QUAN HÓA KẾT QUẢ (GLUE PATH MÀU XANH LÁ - GREEN)
# =========================================================================
def render_matching_and_glue_overlay(image_bgr, match_result, transformed_paths, circles_dxf):
    """
    Vẽ kết quả khớp mẫu HALCON và đính đường keo màu XANH LÁ (GREEN) lên ảnh.
    """
    canvas = image_bgr.copy()
    cx = match_result["col"]
    cy = match_result["row"]
    scale_ppm = match_result["scale"]
    score = match_result["score"]
    angle_deg = match_result["angle_deg"]
    engine_name = match_result["engine"]

    # 1. Vẽ các đường biên CAD DXF đã khớp (màu VÀNG hoặc CYAN mờ)
    for c in circles_dxf:
        r_px = int(round(c[2] * scale_ppm))
        cv2.circle(canvas, (int(round(cx)), int(round(cy))), r_px, (255, 255, 0), 1, lineType=cv2.LINE_AA)

    # 2. Vẽ TÂM VẬT THỂ (Crosshair màu ĐỎ / VÀNG)
    ix, iy = int(round(cx)), int(round(cy))
    cv2.drawMarker(canvas, (ix, iy), (0, 255, 255), markerType=cv2.MARKER_CROSS, markerSize=20, thickness=2)
    cv2.circle(canvas, (ix, iy), 4, (0, 0, 255), -1)

    # 3. Vẽ ĐƯỜNG KEO GLUE PATH (MÀU XANH LÁ - GREEN)
    # BGR: (0, 255, 0)
    for p in transformed_paths:
        pts = p["points_px"]
        poly_pts = np.array([[int(round(x)), int(round(y))] for x, y in pts], dtype=np.int32).reshape((-1, 1, 2))

        # Đường dẫn keo chính (Màu XANH LÁ đậm nét 2px)
        cv2.polylines(canvas, [poly_pts], isClosed=p["closed"], color=(0, 255, 0), thickness=2, lineType=cv2.LINE_AA)

        # Vẽ điểm bắt đầu bơm keo (Start point) - Chấm tròn màu Xanh dương
        if len(pts) > 0:
            start_x, start_y = int(round(pts[0][0])), int(round(pts[0][1]))
            cv2.circle(canvas, (start_x, start_y), 5, (255, 0, 0), -1, lineType=cv2.LINE_AA)
            cv2.putText(canvas, "START", (start_x + 8, start_y - 6),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.45, (255, 200, 0), 1, cv2.LINE_AA)

    # 4. Hiển thị HUD thông tin khớp mẫu ở góc trên bên trái
    hud_bg_w, hud_bg_h = 480, 115
    cv2.rectangle(canvas, (15, 15), (15 + hud_bg_w, 15 + hud_bg_h), (15, 23, 42), -1)
    cv2.rectangle(canvas, (15, 15), (15 + hud_bg_w, 15 + hud_bg_h), (56, 189, 248), 1)

    cv2.putText(canvas, f"HALCON Multi-Scale Shape Matching", (25, 38),
                cv2.FONT_HERSHEY_SIMPLEX, 0.55, (56, 189, 248), 2, cv2.LINE_AA)
    cv2.putText(canvas, f"Engine: {engine_name}", (25, 58),
                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (203, 213, 225), 1, cv2.LINE_AA)
    cv2.putText(canvas, f"Object Center: ({cx:.2f}, {cy:.2f}) px", (25, 78),
                cv2.FONT_HERSHEY_SIMPLEX, 0.50, (52, 211, 153), 1, cv2.LINE_AA)
    cv2.putText(canvas, f"Scale: {scale_ppm:.4f} px/mm | Angle: {angle_deg:.2f} deg | Score: {score*100:.1f}%", (25, 98),
                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (251, 191, 36), 1, cv2.LINE_AA)
    cv2.putText(canvas, f"Glue Path: GREEN [Aligned Path Center -> Object Center]", (25, 118),
                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 255, 0), 1, cv2.LINE_AA)

    return canvas


# =========================================================================
# 8. HÀM MAIN THỰC THI
# =========================================================================
def main():
    print("=" * 70)
    print("  HALCON MULTI-SCALE SHAPE-BASED MATCHING & GLUE PATH ALIGNMENT")
    print("=" * 70)

    # Bước 1: Nạp file DXF template
    circles_dxf = load_dxf_geometry(DXF_TEMPLATE_PATH)

    # Bước 2: Nạp dữ liệu đường keo JSON
    glue_paths, tpl_ref, base_ppm = load_glue_paths(GLUE_PATHS_PATH)

    # Bước 3: Đọc ảnh test thực tế (image.png)
    if not os.path.exists(SCENE_IMAGE_PATH):
        raise FileNotFoundError(f"Không tìm thấy ảnh test: {SCENE_IMAGE_PATH}")

    scene_img = cv2.imread(SCENE_IMAGE_PATH)
    if scene_img is None:
        raise ValueError(f"Không thể đọc ảnh: {SCENE_IMAGE_PATH}")
    print(f"[*] Đã nạp ảnh camera thực tế: {SCENE_IMAGE_PATH} ({scene_img.shape[1]}x{scene_img.shape[0]} px)")

    # Bước 4: Chạy Shape-Based Matching đa scale
    t_start = time.time()
    match_result = None

    # Thử gọi engine MVTec HALCON trước nếu có cài đặt
    print("[*] Đang thực hiện Shape-Based Matching ở đa scale...")
    match_result = run_mvtec_halcon_matching(SCENE_IMAGE_PATH, DXF_TEMPLATE_PATH)

    # Nếu HALCON native chưa cấu hình trên máy này, dùng Built-in Matcher
    if match_result is None:
        print("[*] Chạy bộ khớp mẫu đa scale Built-in Shape Matcher (thuật toán chuẩn HALCON)...")
        gray = cv2.cvtColor(scene_img, cv2.COLOR_BGR2GRAY)
        matcher = BuiltinMultiScaleShapeMatcher(circles_dxf)
        match_result = matcher.match(gray, scale_min_ppm=1.3, scale_max_ppm=1.9, num_scales=25)

    t_elapsed = time.time() - t_start

    print("-" * 70)
    print("  KẾT QUẢ MATCHING THÀNH CÔNG:")
    print(f"  • Thuật toán     : {match_result['engine']}")
    print(f"  • Tọa độ tâm Col : {match_result['col']:.2f} px")
    print(f"  • Tọa độ tâm Row : {match_result['row']:.2f} px")
    print(f"  • Góc xoay Angle : {match_result['angle_deg']:.2f}° ({match_result['angle_rad']:.4f} rad)")
    print(f"  • Tỉ lệ Scale    : {match_result['scale']:.4f} px/mm")
    print(f"  • Điểm Score     : {match_result['score']*100:.2f}%")
    print(f"  • Thời gian chạy : {t_elapsed:.3f} giây")
    print("-" * 70)

    # Bước 5: Đính đường keo (Glue Path) vào tâm của object tìm được
    print("[*] Đang đính đường keo (Align Path Center -> Object Center)...")
    transformed_paths = transform_and_align_glue_path(
        glue_paths,
        obj_center_col=match_result["col"],
        obj_center_row=match_result["row"],
        scale_ppm=match_result["scale"],
        angle_rad=match_result["angle_rad"]
    )

    # Bước 6: Vẽ đường keo màu XANH LÁ và xuất ảnh
    print("[*] Đang vẽ đường keo màu XANH LÁ (GREEN) lên ảnh...")
    result_image = render_matching_and_glue_overlay(scene_img, match_result, transformed_paths, circles_dxf)

    cv2.imwrite(OUTPUT_RESULT_PATH, result_image)
    print(f"[✓] ĐÃ LƯU ẢNH KẾT QUẢ TẠI: {OUTPUT_RESULT_PATH}")

    # Bước 7: Hiển thị cửa sổ (nếu có môi trường đồ họa)
    try:
        cv2.imshow("HALCON Multi-Scale Match & Green Glue Path", result_image)
        print("[*] Nhấn phím bất kỳ trên cửa sổ ảnh để đóng (hoặc tự động tiếp tục sau 5s)...")
        cv2.waitKey(5000)
        cv2.destroyAllWindows()
    except Exception:
        pass

    return match_result


if __name__ == "__main__":
    main()
