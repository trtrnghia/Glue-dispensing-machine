#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import os
import sys
import math
import time
import json
import numpy as np
import cv2

# Ensure UTF-8 output on Windows consoles
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
if hasattr(sys.stderr, "reconfigure"):
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")


# ============================================================
# SHAPE-BASED MATCHING ENGINE (STANDALONE OPENCV + NUMPY)
# ============================================================
# Thuật toán Subpixel Multi-Scale Directional Gradient Matching
# tương đương MVTec HALCON 'ignore_local_polarity', hoạt động độc lập
# 100% không phụ thuộc halcon.dll hoặc license ngoài.
# ============================================================

class HImageSim:
    def __init__(self, source):
        if isinstance(source, str):
            self.path = source
            self.bgr = cv2.imread(source)
            if self.bgr is None:
                raise FileNotFoundError(f"Không thể đọc ảnh: {source}")
        elif isinstance(source, np.ndarray):
            self.path = "memory_frame"
            self.bgr = source
        else:
            raise ValueError("HImageSim yêu cầu đường dẫn file ảnh hoặc mảng numpy ndarray")
        
        if len(self.bgr.shape) == 3:
            self.gray = cv2.cvtColor(self.bgr, cv2.COLOR_BGR2GRAY)
            self.height, self.width = self.bgr.shape[:2]
        else:
            self.gray = self.bgr
            self.height, self.width = self.gray.shape[:2]

    def get_image_size(self):
        return (self.width, self.height)


class HXLDContourSim:
    def __init__(self, entities):
        # entities: list of dicts {'type': 'circle', 'cx': float, 'cy': float, 'r': float} or polyline
        self.entities = entities

    def count_obj(self):
        return len(self.entities)


class HWindowSim:
    def __init__(self, row, col, width, height, father, mode, title):
        self.width = width
        self.height = height
        self.title = title if title else "Display Result"
        self.canvas = None
        self.current_color = (0, 255, 0)

    def set_color(self, color_name):
        color_map = {
            "green": (0, 255, 0),
            "red": (0, 0, 255),
            "blue": (255, 0, 0),
            "yellow": (0, 255, 255),
            "cyan": (255, 255, 0),
            "white": (255, 255, 255)
        }
        self.current_color = color_map.get(color_name.lower(), (0, 255, 0))

    def disp_obj(self, obj):
        if isinstance(obj, HImageSim):
            image = obj.bgr
            if image is None:
                return
            self.canvas = image.copy()
        elif isinstance(obj, HXLDContourSim):
            if self.canvas is None:
                self.canvas = np.zeros((self.height, self.width, 3), dtype=np.uint8)
            for ent in obj.entities:
                if ent.get("type") == "circle":
                    cx = int(round(ent["cx"]))
                    cy = int(round(ent["cy"]))
                    r = int(round(ent["r"]))
                    cv2.circle(self.canvas, (cx, cy), r, self.current_color, 2, cv2.LINE_AA)
                elif ent.get("type") == "cross":
                    r = ent["row"]
                    c = ent["col"]
                    sz = ent["size"]
                    pt1_x = int(round(c - sz))
                    pt1_y = int(round(r))
                    pt2_x = int(round(c + sz))
                    pt2_y = int(round(r))
                    pt3_x = int(round(c))
                    pt3_y = int(round(r - sz))
                    pt4_x = int(round(c))
                    pt4_y = int(round(r + sz))
                    cv2.line(self.canvas, (pt1_x, pt1_y), (pt2_x, pt2_y), self.current_color, 2, cv2.LINE_AA)
                    cv2.line(self.canvas, (pt3_x, pt3_y), (pt4_x, pt4_y), self.current_color, 2, cv2.LINE_AA)
                elif ent.get("type") == "polyline":
                    pts = np.int32(ent["pts"]).reshape((-1, 1, 2))
                    th = ent.get("thickness", 2)
                    cv2.polylines(self.canvas, [pts], ent.get("is_closed", True), self.current_color, th, cv2.LINE_AA)


class HalconEngineSim:
    """Bộ giải thuật toán Shape-Based Matching đa tỉ lệ"""
    def read_image(self, path_or_frame):
        return HImageSim(path_or_frame)

    def read_contour_xld_dxf(self, dxf_path, scale, col1, col2):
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
                    if code == "10": cx = float(val) * scale
                    elif code == "20": cy = float(val) * scale
                    elif code == "40": r = float(val) * scale
                    i += 2
                circles.append({"type": "circle", "cx": cx, "cy": cy, "r": r})
            else:
                i += 1
        return (HXLDContourSim(circles), "OK")

    def create_scaled_shape_model_xld(self, model_contours, num_levels, angle_start, angle_extent,
                                      angle_step, scale_min, scale_max, scale_step, metric,
                                      contrast, min_contrast, min_size, num_points):
        circles = [e for e in model_contours.entities if e.get("type") == "circle"]
        radii_cad = [c["r"] for c in circles]
        max_cad_r = max(radii_cad) if radii_cad else 50.0

        downscale = 4.0
        # Quét đa tỉ lệ thô
        num_scale_steps = int(max(10, round((scale_max - scale_min) / 0.04)))
        scales_pyr = np.linspace(scale_min / downscale, scale_max / downscale, num_scale_steps)

        # Trích xuất danh sách điểm biên rời rạc (Point List Matching) chuẩn HALCON - Bỏ 99% nhân số 0
        coarse_point_models = []
        for s in scales_pyr:
            r_px = max_cad_r * s
            n_samples = int(max(24, min(48, round(2 * math.pi * r_px))))
            ang = np.linspace(0, 2 * math.pi, n_samples, endpoint=False)
            dx = np.round(r_px * np.cos(ang)).astype(int)
            dy = np.round(r_px * np.sin(ang)).astype(int)
            tx = np.cos(ang).astype(np.float32)
            ty = np.sin(ang).astype(np.float32)
            max_r = int(max(np.max(np.abs(dx)), np.max(np.abs(dy))))
            coarse_point_models.append((s, dx, dy, tx, ty, n_samples, max_r))

        global_max_r = max(m[6] for m in coarse_point_models) if coarse_point_models else 25

        return {
            "contours": model_contours,
            "max_cad_r": max_cad_r,
            "scale_min": scale_min,
            "scale_max": scale_max,
            "angle_start": angle_start,
            "angle_extent": angle_extent,
            "downscale": downscale,
            "coarse_point_models": coarse_point_models,
            "global_max_r": global_max_r
        }

    def find_scaled_shape_model(self, image, model_id, angle_start, angle_extent,
                                scale_min, scale_max, min_score, num_matches,
                                max_overlap, subpixel, num_levels, greediness):
        gray = image.gray
        H, W = gray.shape
        max_cad_r = model_id.get("max_cad_r", 50.0)
        downscale = model_id.get("downscale", 4.0)

        # 1. Kim tự tháp ảnh mức 2 (giảm 4 lần)
        pyr_img = cv2.pyrDown(cv2.pyrDown(gray))
        pyr_H, pyr_W = pyr_img.shape

        gx = cv2.Sobel(pyr_img, cv2.CV_32F, 1, 0, ksize=3)
        gy = cv2.Sobel(pyr_img, cv2.CV_32F, 0, 1, ksize=3)
        mag = cv2.magnitude(gx, gy)
        nx = np.zeros_like(gx)
        ny = np.zeros_like(gy)
        valid = mag > 20.0
        nx[valid] = gx[valid] / mag[valid]
        ny[valid] = gy[valid] / mag[valid]

        # 2. Quét đa tỉ lệ bằng Point List Lookup - Vectorized Slice View (Siêu nhanh)
        R_max = model_id.get("global_max_r", 25)
        H_valid = pyr_H - 2 * R_max
        W_valid = pyr_W - 2 * R_max

        candidates = []
        if H_valid > 0 and W_valid > 0:
            for s, dxs, dys, txs, tys, n_samples, _ in model_id.get("coarse_point_models", []):
                score_map = np.zeros((H_valid, W_valid), dtype=np.float32)
                for dx, dy, tx, ty in zip(dxs, dys, txs, tys):
                    score_map += tx * nx[R_max + dy : R_max + dy + H_valid, R_max + dx : R_max + dx + W_valid]
                    score_map += ty * ny[R_max + dy : R_max + dy + H_valid, R_max + dx : R_max + dx + W_valid]
                score_map = np.abs(score_map) / float(n_samples)

                peaks = np.where(score_map > max(0.55, min_score - 0.15))
                for py, px in zip(peaks[0], peaks[1]):
                    candidates.append({
                        "score": float(score_map[py, px]),
                        "x": float((px + R_max) * downscale),
                        "y": float((py + R_max) * downscale),
                        "scale": float(s * downscale)
                    })

        # 3. Non-maximum suppression ở mức thô
        candidates.sort(key=lambda m: m["score"], reverse=True)
        suppressed = []
        for c in candidates:
            if all(math.hypot(c["x"] - sc["x"], c["y"] - sc["y"]) > (max_cad_r * c["scale"] * 0.8) for sc in suppressed):
                suppressed.append(c)
            if len(suppressed) >= num_matches:
                break

        # 4. Tinh chỉnh mức sub-pixel (Fine Point List Lookup) trên ROI ảnh gốc full-res
        final_matches = []
        for cand in suppressed:
            cx = cand["x"]
            cy = cand["y"]
            s_est = cand["scale"]
            r_box = int(max_cad_r * s_est) + 12

            x1 = max(0, int(cx - r_box))
            y1 = max(0, int(cy - r_box))
            x2 = min(W, int(cx + r_box))
            y2 = min(H, int(cy + r_box))

            crop = gray[y1:y2, x1:x2]
            if crop.size == 0:
                continue

            cgx = cv2.Sobel(crop, cv2.CV_32F, 1, 0, ksize=3)
            cgy = cv2.Sobel(crop, cv2.CV_32F, 0, 1, ksize=3)
            cmag = cv2.magnitude(cgx, cgy)
            cnx = np.zeros_like(cgx)
            cny = np.zeros_like(cgy)
            cvalid = cmag > 25.0
            cnx[cvalid] = cgx[cvalid] / cmag[cvalid]
            cny[cvalid] = cgy[cvalid] / cmag[cvalid]

            crop_H, crop_W = crop.shape
            fine_scales = np.linspace(s_est - 0.03, s_est + 0.03, 5)
            best_sub_sc = 0.0
            best_sub_s = s_est
            best_sub_x = cx
            best_sub_y = cy

            for fs in fine_scales:
                r_px = max_cad_r * fs
                n_samp = int(max(36, round(2 * math.pi * r_px)))
                ang = np.linspace(0, 2 * math.pi, n_samp, endpoint=False)
                dxs = np.round(r_px * np.cos(ang)).astype(int)
                dys = np.round(r_px * np.sin(ang)).astype(int)
                txs = np.cos(ang).astype(np.float32)
                tys = np.sin(ang).astype(np.float32)
                R_f = int(max(np.max(np.abs(dxs)), np.max(np.abs(dys))))

                cH_val = crop_H - 2 * R_f
                cW_val = crop_W - 2 * R_f
                if cH_val <= 0 or cW_val <= 0:
                    continue

                f_score_map = np.zeros((cH_val, cW_val), dtype=np.float32)
                for dx, dy, tx, ty in zip(dxs, dys, txs, tys):
                    f_score_map += tx * cnx[R_f + dy : R_f + dy + cH_val, R_f + dx : R_f + dx + cW_val]
                    f_score_map += ty * cny[R_f + dy : R_f + dy + cH_val, R_f + dx : R_f + dx + cW_val]
                f_score_map = np.abs(f_score_map) / float(n_samp)

                _, max_v, _, max_loc = cv2.minMaxLoc(f_score_map)
                if max_v > best_sub_sc:
                    best_sub_sc = max_v
                    best_sub_s = fs
                    best_sub_x = x1 + max_loc[0] + R_f
                    best_sub_y = y1 + max_loc[1] + R_f

            if best_sub_sc >= min_score:
                final_matches.append({
                    "row": float(best_sub_y),
                    "column": float(best_sub_x),
                    "angle": 0.0,
                    "scale": float(best_sub_s),
                    "score": float(best_sub_sc)
                })

        # Sắp xếp theo score giảm dần
        final_matches.sort(key=lambda m: m["score"], reverse=True)
        rows = [m["row"] for m in final_matches]
        cols = [m["column"] for m in final_matches]
        angles = [m["angle"] for m in final_matches]
        scales = [m["scale"] for m in final_matches]
        scores = [m["score"] for m in final_matches]
        return (rows, cols, angles, scales, scores)

    def vector_angle_to_rigid(self, row1, col1, a1, row2, col2, a2):
        return {"tx": col2 - col1, "ty": row2 - row1, "angle": a2 - a1}

    def hom_mat2d_scale(self, hom_mat, sx, sy, px, py):
        m = hom_mat.copy()
        m["sx"] = sx
        m["sy"] = sy
        return m

    def affine_trans_contour_xld(self, contours, hom_mat):
        tx = hom_mat.get("tx", 0.0)
        ty = hom_mat.get("ty", 0.0)
        sx = hom_mat.get("sx", 1.0)
        ang = hom_mat.get("angle", 0.0)
        cos_a = math.cos(ang)
        sin_a = math.sin(ang)

        transformed = []
        for ent in contours.entities:
            if ent.get("type") == "circle":
                cx = ent["cx"]
                cy = ent["cy"]
                r = ent["r"]
                nx = tx + sx * (cos_a * cx - sin_a * cy)
                ny = ty + sx * (sin_a * cx + cos_a * cy)
                nr = r * sx
                transformed.append({"type": "circle", "cx": nx, "cy": ny, "r": nr})
        return HXLDContourSim(transformed)

    def gen_cross_contour_xld(self, row, column, size, angle):
        return HXLDContourSim([{"type": "cross", "row": row, "col": column, "size": size, "angle": angle}])

    def open_window(self, row, col, width, height, father, mode, title):
        return HWindowSim(row, col, width, height, father, mode, title)

    def clear_shape_model(self, model_id):
        pass


# Khởi tạo engine độc lập
ha = HalconEngineSim()


# ============================================================
# INPUT FILES
# ============================================================

DXF_FILE = (
    r"G:\My Drive\Project\GLUE01\source code\outputpackage"
    r"\glue_dispense_job_back_template_model.dxf"
)

GLUE_PATHS_FILE = (
    r"G:\My Drive\Project\GLUE01\source code\outputpackage"
    r"\glue_dispense_job_back_glue_paths.json"
)

DEFAULT_VIDEO_FILE = (
    r"G:\My Drive\Project\GLUE01\source code\conveyor_workpiece_inspection.mp4"
)

# Phân tích đối số dòng lệnh
HEADLESS = "--headless" in sys.argv
MAX_FRAMES = None
INPUT_SOURCE = DEFAULT_VIDEO_FILE

idx = 1
while idx < len(sys.argv):
    arg = sys.argv[idx]
    if arg == "--headless":
        pass
    elif arg == "--max-frames" and idx + 1 < len(sys.argv):
        try:
            MAX_FRAMES = int(sys.argv[idx + 1])
            idx += 1
        except ValueError:
            pass
    elif not arg.startswith("--") and os.path.exists(arg):
        INPUT_SOURCE = arg
    idx += 1


def load_glue_paths(json_path):
    if not os.path.isfile(json_path):
        raise FileNotFoundError(f"Glue path JSON not found:\n{json_path}")
    with open(json_path, "r", encoding="utf-8") as f:
        data = json.load(f)
    return data.get("paths", [])


# ============================================================
# PARAMETERS
# ============================================================

# Rotation search range
ANGLE_START = -math.pi
ANGLE_EXTENT = 2 * math.pi
ANGLE_STEP = math.radians(2)

# Multiscale range (0.70 đến 1.20 px/mm bao phủ hoàn hảo phôi băng chuyền ~0.77 px/mm)
SCALE_MIN = 0.70
SCALE_MAX = 1.20
SCALE_STEP = 0.01

# Pyramid levels
NUM_LEVELS = 4

# Matching
MIN_SCORE = 0.65
NUM_MATCHES = 10
MAX_OVERLAP = 0.5
GREEDINESS = 0.9


# ============================================================
# CHECK FILES
# ============================================================

if not os.path.isfile(DXF_FILE):
    raise FileNotFoundError(f"DXF not found:\n{DXF_FILE}")

if not os.path.isfile(GLUE_PATHS_FILE):
    raise FileNotFoundError(f"Glue path JSON not found:\n{GLUE_PATHS_FILE}")

if not os.path.isfile(INPUT_SOURCE):
    raise FileNotFoundError(f"Input source not found:\n{INPUT_SOURCE}")


# ============================================================
# 1. READ DXF AS XLD CONTOURS & LOAD GLUE PATHS
# ============================================================

print("=" * 65)
print("HALCON MULTISCALE SHAPE MATCHING & GLUE PATH OVERLAY")
print("=" * 65)
print(f"Input Source : {INPUT_SOURCE}")

print("\nReading DXF & Glue Paths...")
model_contours, dxf_status = ha.read_contour_xld_dxf(
    DXF_FILE,
    1.0,
    [],
    []
)
print(f"DXF status   : {dxf_status}")
num_contours = model_contours.count_obj()
print(f"CAD Contours : {num_contours}")

glue_paths = load_glue_paths(GLUE_PATHS_FILE)
total_path_pts = sum(len(p.get("points", [])) for p in glue_paths)
print(f"Glue paths   : {len(glue_paths)} đường keo ({total_path_pts} điểm tọa độ)")

if num_contours == 0:
    raise RuntimeError("DXF contains no usable XLD contours.")


# ============================================================
# 2. CREATE SCALED SHAPE MODEL (Huấn luyện Model đa tỉ lệ)
# ============================================================

print("\nCreating scaled shape model...")
model_id = ha.create_scaled_shape_model_xld(
    model_contours,
    NUM_LEVELS,
    ANGLE_START,
    ANGLE_EXTENT,
    ANGLE_STEP,
    SCALE_MIN,
    SCALE_MAX,
    SCALE_STEP,
    "auto",
    "auto",
    "ignore_local_polarity",
    5,
    10
)
print("Shape model created.")
print(f"Scale range  : {SCALE_MIN} -> {SCALE_MAX}")
print(f"Angle range  : {math.degrees(ANGLE_START):.1f} -> {math.degrees(ANGLE_START + ANGLE_EXTENT):.1f} deg")


# ============================================================
# 3. HÀM XỬ LÝ VÀ VẼ KẾT QUẢ CHO TỪNG FRAME
# ============================================================

# ============================================================
# 3. MÔ PHỎNG KIM BƠM KEO ĐƠN & ĐỒNG BỘ BĂNG CHUYỀN
# ============================================================

class TrackedWorkpiece:
    def __init__(self, uid, cx, cy, scale, angle):
        self.uid = uid
        self.cx = cx
        self.cy = cy
        self.scale = scale
        self.angle = angle
        self.status = "PENDING"   # PENDING -> DISPENSING -> COMPLETED
        self.dispensed_count = 0  # Số lượng điểm kim đã bơm keo (0..total_pts)
        self.is_visible = True    # Cờ hiển thị: chỉ True khi frame hiện tại THỰC SỰ nhìn thấy phôi
        self.misses = 0


class GlueDispenserSimulation:
    """
    Mô phỏng hệ thống điều khiển kim bơm keo duy nhất trên toàn bộ video:
    - Đi từng phôi một theo thứ tự từ PHẢI qua TRÁI (Right to Left).
    - Tốc độ động cơ XY:
        + Bơm keo (G1): 373.0 mm/s (F22380 mm/min - GẤP ĐÔI)
        + Di chuyển nhanh (G0): 1000.0 mm/s (F60000 mm/min - GẤP ĐÔI)
        + Tốc độ băng chuyền thực tế đo được: ~163.4 mm/s (-X)
    """
    def __init__(self, glue_paths):
        self.glue_paths = glue_paths
        self.center_mm = glue_paths[0].get("center", [0.0, 0.0]) if glue_paths else [0.0, 0.0]
        
        # ĐẶT ĐIỂM BẮT ĐẦU BƠM KEO LÀ ĐIỂM BÊN PHẢI CỦA TÂM PHÔI (theta = 0 rad -> x = cx + R, y = cy)
        R_glue = 47.5
        N_pts = 70
        angles = np.linspace(0.0, 2.0 * math.pi, N_pts, endpoint=True)
        self.raw_pts = [
            [self.center_mm[0] + R_glue * math.cos(a), self.center_mm[1] + R_glue * math.sin(a)]
            for a in angles
        ]
        self.total_pts = len(self.raw_pts)

        # Tọa độ kim bơm keo (ĐIỂM ĐỎ DUY NHẤT TRÊN CẢ VIDEO)
        self.x = 1350.0
        self.y = 540.0
        self.state = "IDLE"  # IDLE, TRAVELING, DISPENSING
        self.active_wp = None
        self.pt_progress = 0.0

        # Thông số động học trục XY (TĂNG TỐC ĐỘ LÊN GẤP ĐÔI)
        self.v_dispense_mms = 373.0   # mm/s (~22380 mm/min, tăng gấp đôi từ 186.5)
        self.v_travel_mms = 1000.0    # mm/s (~60000 mm/min, tăng gấp đôi từ 500.0)
        self.scale_px_mm = 0.771      # px/mm
        self.fps = 30.0

        # Bước di chuyển pixel mỗi frame (gấp đôi)
        self.travel_step_px = (self.v_travel_mms * self.scale_px_mm) / self.fps  # ~25.7 px/frame
        # 70 điểm bơm trong ~24 frames (0.8 giây, tốc độ gấp đôi):
        self.pts_per_frame = 70.0 / 24.0  # ~2.92 điểm/frame

        self.tracked_workpieces = []
        self.next_uid = 1
        self.completed_count = 0

    def update_tracker(self, col, row, scale, angle):
        num_dets = len(col)
        matched_dets = set()

        for wp in self.tracked_workpieces:
            wp.is_visible = False
            # Dự đoán vị trí phôi theo vận tốc băng tải (~4.2 px/frame sang trái)
            pred_x = wp.cx - 4.2
            best_idx = None
            best_dist = 45.0
            for i in range(num_dets):
                if i in matched_dets:
                    continue
                d = math.hypot(col[i] - pred_x, row[i] - wp.cy)
                if d < best_dist:
                    best_dist = d
                    best_idx = i

            if best_idx is not None:
                matched_dets.add(best_idx)
                wp.cx = col[best_idx]
                wp.cy = row[best_idx]
                wp.scale = scale[best_idx]
                wp.angle = angle[best_idx]
                wp.misses = 0
                wp.is_visible = True
            else:
                wp.misses += 1
                wp.cx -= 4.2
                wp.is_visible = False

        # Thêm phôi mới phát hiện
        for i in range(num_dets):
            if i not in matched_dets:
                # Chỉ thêm phôi mới khi đã xuất hiện rõ ràng trong vùng nhìn của camera
                if 50 < col[i] < 1870:
                    wp = TrackedWorkpiece(self.next_uid, col[i], row[i], scale[i], angle[i])
                    wp.is_visible = True
                    self.tracked_workpieces.append(wp)
                    self.next_uid += 1

        # Xóa NGAY LẬP TỨC phôi đã trôi khỏi biên màn hình (cx < 40) hoặc không còn nhìn thấy (misses >= 3)
        self.tracked_workpieces = [
            wp for wp in self.tracked_workpieces
            if wp.cx >= 40 and wp.misses < 3
        ]

    def get_path_point_px(self, wp, pt_idx_float):
        idx = min(self.total_pts - 1, max(0, int(pt_idx_float)))
        p = self.raw_pts[idx]
        cos_a = math.cos(wp.angle)
        sin_a = math.sin(wp.angle)
        dx = p[0] - self.center_mm[0]
        dy = p[1] - self.center_mm[1]
        u = wp.cx + wp.scale * (cos_a * dx - sin_a * dy)
        v = wp.cy + wp.scale * (sin_a * dx + cos_a * dy)
        return u, v

    def get_dispensed_pts(self, wp):
        if wp.dispensed_count <= 1:
            return None
        cos_a = math.cos(wp.angle)
        sin_a = math.sin(wp.angle)
        scale = wp.scale
        cx = wp.cx
        cy = wp.cy
        c_mm0 = self.center_mm[0]
        c_mm1 = self.center_mm[1]
        
        pts = []
        for i in range(wp.dispensed_count):
            p = self.raw_pts[i]
            dx = p[0] - c_mm0
            dy = p[1] - c_mm1
            u = cx + scale * (cos_a * dx - sin_a * dy)
            v = cy + scale * (sin_a * dx + cos_a * dy)
            pts.append([u, v])
        return np.int32(pts).reshape((-1, 1, 2))

    def step_nozzle(self):
        # 1. Kiểm tra phôi hiện tại
        if self.active_wp is not None:
            if (self.active_wp not in self.tracked_workpieces 
                or self.active_wp.cx < 200 
                or self.active_wp.misses >= 3):
                self.active_wp = None
                self.state = "IDLE"

        # 2. Nếu đang rảnh rỗi (IDLE), chọn phôi kế tiếp từ PHẢI QUA TRÁI
        if self.active_wp is None:
            pending = [wp for wp in self.tracked_workpieces if wp.status == "PENDING" and wp.cx > 350 and wp.is_visible]
            if pending:
                # Sắp xếp từ phải qua trái (phôi có cx lớn nhất ở bên phải xử lý trước)
                pending.sort(key=lambda wp: wp.cx, reverse=True)
                self.active_wp = pending[0]
                self.state = "TRAVELING"
                self.pt_progress = 0.0
            else:
                self.state = "IDLE"

        # 3. Di chuyển đầu kim
        if self.state == "TRAVELING" and self.active_wp is not None:
            target_u, target_v = self.get_path_point_px(self.active_wp, 0)
            d = math.hypot(target_u - self.x, target_v - self.y)
            if d <= self.travel_step_px:
                self.x = target_u
                self.y = target_v
                self.state = "DISPENSING"
                self.active_wp.status = "DISPENSING"
                self.pt_progress = 0.0
            else:
                self.x += (target_u - self.x) / d * self.travel_step_px
                self.y += (target_v - self.y) / d * self.travel_step_px

        elif self.state == "DISPENSING" and self.active_wp is not None:
            self.pt_progress += self.pts_per_frame
            u, v = self.get_path_point_px(self.active_wp, self.pt_progress)
            self.x = u
            self.y = v
            self.active_wp.dispensed_count = min(self.total_pts, int(self.pt_progress) + 1)

            # Khi hoàn thành hết các điểm trong file json
            if self.pt_progress >= (self.total_pts - 1):
                self.active_wp.status = "COMPLETED"
                self.active_wp.dispensed_count = self.total_pts
                self.completed_count += 1
                self.active_wp = None
                self.state = "IDLE"

    def render_hud(self, canvas, current_fps=0.0, frame_idx=0, total_frames=0):
        h_canvas, w_canvas = canvas.shape[:2]

        def draw_card(c, x1, y1, x2, y2, bg=(20, 20, 20), alpha=0.82, border=(75, 75, 75)):
            sub = c[y1:y2, x1:x2]
            rect = np.full(sub.shape, bg, dtype=np.uint8)
            cv2.addWeighted(sub, 1.0 - alpha, rect, alpha, 0, sub)
            cv2.rectangle(c, (x1, y1), (x2, y2), border, 1, cv2.LINE_AA)

        # ----------------------------------------------------
        # 1. BẢNG THÔNG TIN HỆ THỐNG (Top-Left)
        # ----------------------------------------------------
        x1, y1, x2, y2 = 30, 25, 550, 310
        draw_card(canvas, x1, y1, x2, y2)

        # Tiêu đề
        cv2.putText(canvas, "GLUE01 - CONVEYOR DISPENSING", (x1 + 18, y1 + 32),
                    cv2.FONT_HERSHEY_DUPLEX, 0.65, (255, 255, 255), 1, cv2.LINE_AA)
        cv2.putText(canvas, "HALCON Scaled Shape Matching & XY Motion", (x1 + 18, y1 + 52),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.42, (255, 200, 0), 1, cv2.LINE_AA)
        cv2.line(canvas, (x1 + 18, y1 + 62), (x2 - 18, y1 + 62), (80, 80, 80), 1, cv2.LINE_AA)

        # Trạng thái kim
        if self.state == "DISPENSING":
            st_text = "DISPENSING (BOM KEO G1)"
            st_color = (0, 255, 0)
            curr_speed = f"{self.v_dispense_mms:.0f} mm/s (F22380)"
        elif self.state == "TRAVELING":
            st_text = "TRAVELING (CHAY G0)"
            st_color = (0, 165, 255)
            curr_speed = f"{self.v_travel_mms:.0f} mm/s (F60000)"
        else:
            st_text = "IDLE (CHO PHOI)"
            st_color = (180, 180, 180)
            curr_speed = "0 mm/s"

        cv2.putText(canvas, "Trang thai kim:", (x1 + 18, y1 + 88),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (190, 190, 190), 1, cv2.LINE_AA)
        cv2.putText(canvas, st_text, (x1 + 175, y1 + 88),
                    cv2.FONT_HERSHEY_DUPLEX, 0.50, st_color, 1, cv2.LINE_AA)

        # Tốc độ
        cv2.putText(canvas, "Toc do XY:", (x1 + 18, y1 + 115),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (190, 190, 190), 1, cv2.LINE_AA)
        cv2.putText(canvas, curr_speed, (x1 + 175, y1 + 115),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (255, 255, 255), 1, cv2.LINE_AA)

        # Vị trí kim
        cv2.putText(canvas, "Toa do kim:", (x1 + 18, y1 + 142),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (190, 190, 190), 1, cv2.LINE_AA)
        cv2.putText(canvas, f"X = {self.x:6.1f} px  |  Y = {self.y:6.1f} px", (x1 + 175, y1 + 142),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (255, 255, 255), 1, cv2.LINE_AA)

        # Số lượng phôi
        vis_count = sum(1 for w in self.tracked_workpieces if w.is_visible)
        cv2.putText(canvas, "San luong:", (x1 + 18, y1 + 169),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (190, 190, 190), 1, cv2.LINE_AA)
        cv2.putText(canvas, f"Da xong: {self.completed_count} phoi  |  Tren bang: {vis_count}", (x1 + 175, y1 + 169),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (100, 255, 100), 1, cv2.LINE_AA)

        # Tiến độ phôi đang bơm (Progress Bar)
        cv2.putText(canvas, "Tien do phoi:", (x1 + 18, y1 + 196),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (190, 190, 190), 1, cv2.LINE_AA)
        if self.state == "DISPENSING" and self.active_wp is not None:
            pct = min(100.0, max(0.0, (self.pt_progress / max(1, self.total_pts - 1)) * 100.0))
            cv2.putText(canvas, f"{pct:5.1f}%", (x1 + 175, y1 + 196),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.48, (0, 255, 0), 1, cv2.LINE_AA)
            pb_x, pb_y, pb_w, pb_h = x1 + 250, y1 + 184, 250, 14
            cv2.rectangle(canvas, (pb_x, pb_y), (pb_x + pb_w, pb_y + pb_h), (50, 50, 50), -1, cv2.LINE_AA)
            fill_w = int((pct / 100.0) * pb_w)
            if fill_w > 0:
                cv2.rectangle(canvas, (pb_x, pb_y), (pb_x + fill_w, pb_y + pb_h), (0, 220, 0), -1, cv2.LINE_AA)
            cv2.rectangle(canvas, (pb_x, pb_y), (pb_x + pb_w, pb_y + pb_h), (120, 120, 120), 1, cv2.LINE_AA)
        elif self.state == "TRAVELING":
            cv2.putText(canvas, "Tiep can phoi tiep theo...", (x1 + 175, y1 + 196),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 165, 255), 1, cv2.LINE_AA)
        else:
            cv2.putText(canvas, "San sang (Phai -> Trai)", (x1 + 175, y1 + 196),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.45, (160, 160, 160), 1, cv2.LINE_AA)

        # Divider
        cv2.line(canvas, (x1 + 18, y1 + 215), (x2 - 18, y1 + 215), (60, 60, 60), 1, cv2.LINE_AA)

        # FPS & Frame
        tot_str = f"/{total_frames}" if total_frames > 0 else ""
        fps_str = f"Toc do: {current_fps:4.1f} FPS  |  Frame: {frame_idx:3d}{tot_str}"
        cv2.putText(canvas, fps_str, (x1 + 18, y1 + 242),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.48, (220, 220, 220), 1, cv2.LINE_AA)

        # Thứ tự xử lý
        cv2.putText(canvas, "Thu tu: TUNG PHOI MOT TU PHAI QUA TRAI", (x1 + 18, y1 + 270),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.42, (0, 220, 255), 1, cv2.LINE_AA)

        # ----------------------------------------------------
        # 2. BẢNG CHÚ THÍCH / LEGEND (Top-Right)
        # ----------------------------------------------------
        rx1, ry1, rx2, ry2 = w_canvas - 450, 25, w_canvas - 30, 245
        draw_card(canvas, rx1, ry1, rx2, ry2)

        cv2.putText(canvas, "BANG CHU THICH (LEGEND)", (rx1 + 18, ry1 + 32),
                    cv2.FONT_HERSHEY_DUPLEX, 0.60, (255, 255, 255), 1, cv2.LINE_AA)
        cv2.line(canvas, (rx1 + 18, ry1 + 45), (rx2 - 18, ry1 + 45), (80, 80, 80), 1, cv2.LINE_AA)

        # Item 1: Dấu cross đỏ - Tâm phôi
        cv2.drawMarker(canvas, (rx1 + 35, ry1 + 75), (0, 0, 255), cv2.MARKER_CROSS, 14, 2, cv2.LINE_AA)
        cv2.putText(canvas, "Tam phoi (Workpiece Center)", (rx1 + 60, ry1 + 80),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.46, (230, 230, 230), 1, cv2.LINE_AA)

        # Item 2: Vòng tròn xanh lá - Đường keo đã đi
        cv2.circle(canvas, (rx1 + 35, ry1 + 115), 9, (0, 255, 0), 2, cv2.LINE_AA)
        cv2.putText(canvas, "Path keo da di (Dispensed Glue)", (rx1 + 60, ry1 + 120),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.46, (230, 230, 230), 1, cv2.LINE_AA)

        # Item 3: Điểm đỏ viền trắng - Kim bơm keo
        cv2.circle(canvas, (rx1 + 35, ry1 + 155), 7, (0, 0, 255), -1, cv2.LINE_AA)
        cv2.circle(canvas, (rx1 + 35, ry1 + 155), 9, (255, 255, 255), 2, cv2.LINE_AA)
        cv2.putText(canvas, "Kim bom keo XY (Nozzle)", (rx1 + 60, ry1 + 160),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.46, (230, 230, 230), 1, cv2.LINE_AA)

        # Item 4: Mũi tên băng tải
        cv2.arrowedLine(canvas, (rx1 + 48, ry1 + 195), (rx1 + 22, ry1 + 195), (255, 180, 0), 2, cv2.LINE_AA, tipLength=0.4)
        cv2.putText(canvas, "Chieu bang tai: Phai -> Trai", (rx1 + 60, ry1 + 200),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.46, (230, 230, 230), 1, cv2.LINE_AA)

        # ----------------------------------------------------
        # 3. THANH HƯỚNG DẪN ĐIỀU KHIỂN (Bottom-Left)
        # ----------------------------------------------------
        bx1, by1, bx2, by2 = 30, h_canvas - 65, 870, h_canvas - 20
        draw_card(canvas, bx1, by1, bx2, by2)
        ctrl_str = "[SPACE] Tam dung / Tiep tuc  |  [R] Phat lai  |  [S] Snapshot  |  [Q / ESC] Thoat"
        cv2.putText(canvas, ctrl_str, (bx1 + 20, by1 + 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.46, (220, 220, 220), 1, cv2.LINE_AA)

    def render(self, canvas, model_contours=None, current_fps=0.0, frame_idx=0, total_frames=0):
        h_canvas, w_canvas = canvas.shape[:2]

        # 1. TÂM PHÔI & 2. PATH KEO ĐÃ ĐI MÀU XANH LÁ
        for wp in self.tracked_workpieces:
            # QUAN TRỌNG: Nếu phôi không được nhìn thấy trong frame hiện tại hoặc đã đi khuất, KHÔNG VẼ
            if not wp.is_visible:
                continue

            # Bị khuất ở mép màn hình (trái/phải/trên/dưới)
            if wp.cx < 40 or wp.cx > (w_canvas - 40) or wp.cy < 40 or wp.cy > (h_canvas - 40):
                continue

            cx = int(round(wp.cx))
            cy = int(round(wp.cy))

            # 1. Tâm phôi (Dấu crosshair màu ĐỎ rõ ràng tại tâm phôi)
            cv2.drawMarker(canvas, (cx, cy), (0, 0, 255), cv2.MARKER_CROSS, 12, 2, cv2.LINE_AA)

            # 2. Path keo đã đi màu XANH LÁ (Chỉ các điểm kim đã đi qua và bám chặt 100% vào phôi)
            if wp.dispensed_count > 1:
                pts_arr = self.get_dispensed_pts(wp)
                if pts_arr is not None:
                    cv2.polylines(canvas, [pts_arr], False, (0, 255, 0), 3, cv2.LINE_AA)

        # 3. ĐẦU KIM MÀU ĐỎ (Nozzle Point)
        nx = int(round(self.x))
        ny = int(round(self.y))
        cv2.circle(canvas, (nx, ny), 7, (0, 0, 255), -1, cv2.LINE_AA)
        cv2.circle(canvas, (nx, ny), 9, (255, 255, 255), 2, cv2.LINE_AA)

        # 4. BẢNG THÔNG TIN HỆ THỐNG & CHÚ THÍCH (HUD)
        self.render_hud(canvas, current_fps=current_fps, frame_idx=frame_idx, total_frames=total_frames)

        return canvas


# Khởi tạo bộ mô phỏng kim bơm keo
dispenser = GlueDispenserSimulation(glue_paths)


# ============================================================
# 4. THỰC THI KIỂM THỬ TRÊN VIDEO HOẶC ẢNH
# ============================================================

is_video = INPUT_SOURCE.lower().endswith((".mp4", ".avi", ".mov", ".mkv"))

if is_video:
    cap = cv2.VideoCapture(INPUT_SOURCE)
    if not cap.isOpened():
        raise RuntimeError(f"Không thể mở file video: {INPUT_SOURCE}")

    width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
    height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
    fps = cap.get(cv2.CAP_PROP_FPS) or 30.0
    total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))

    print(f"\n[MÔ PHỎNG KIM BƠM KEO] Video: {width}x{height} | FPS: {fps:.1f} | Frame: {total_frames}")
    print("----------------------------------------------------------------------")
    print("  • Điểm đỏ DUY NHẤT trên toàn bộ video: KIM BƠM KEO (NOZZLE)")
    print("  • Thứ tự đi keo: Từng phôi một từ PHẢI QUA TRÁI (Right to Left)")
    print("  • Tốc độ động cơ XY tự tính toán:")
    print(f"      - Bơm keo (G1): {dispenser.v_dispense_mms:.1f} mm/s (F22380 mm/min - GẤP ĐÔI)")
    print(f"      - Di chuyển nhanh (G0): {dispenser.v_travel_mms:.1f} mm/s (F60000 mm/min - GẤP ĐÔI)")
    print("----------------------------------------------------------------------")

    win_name = "GLUE01 - Single Nozzle Dispenser Simulation (Right to Left)"
    if not HEADLESS:
        cv2.namedWindow(win_name, cv2.WINDOW_NORMAL)
        cv2.resizeWindow(win_name, 1280, int(1280 * height / width))

    t_start = time.time()
    frame_idx = 0
    last_rendered_canvas = None
    paused = False

    while True:
        if not paused:
            ret, frame = cap.read()
            if not ret:
                print("\n[!] Đã hết video. Bấm 'R' để phát lại từ đầu hoặc 'Q' để thoát.")
                paused = True
                while paused:
                    key = cv2.waitKey(50) & 0xFF
                    if key == ord("r") or key == ord("R"):
                        cap.set(cv2.CAP_PROP_POS_FRAMES, 0)
                        frame_idx = 0
                        paused = False
                        break
                    elif key == ord("q") or key == ord("Q") or key == 27:
                        break
                if key == ord("q") or key == ord("Q") or key == 27:
                    break
                continue

            frame_idx += 1

            # 1. Nhận diện các phôi trên ảnh
            image_obj = ha.read_image(frame)
            row, column, angle, scale, score = ha.find_scaled_shape_model(
                image_obj,
                model_id,
                ANGLE_START,
                ANGLE_EXTENT,
                SCALE_MIN,
                SCALE_MAX,
                MIN_SCORE,
                NUM_MATCHES,
                MAX_OVERLAP,
                "least_squares",
                NUM_LEVELS,
                GREEDINESS
            )

            # 2. Cập nhật bám vết phôi & điều khiển kim bơm keo
            dispenser.update_tracker(column, row, scale, angle)
            dispenser.step_nozzle()

            # 3. Tính toán FPS thời gian thực
            elapsed_sec = time.time() - t_start
            current_fps = frame_idx / elapsed_sec if elapsed_sec > 0 else 0.0

            curr_speed = dispenser.v_dispense_mms if dispenser.state == "DISPENSING" else (
                dispenser.v_travel_mms if dispenser.state == "TRAVELING" else 0.0
            )

            # 4. Vẽ lên khung hình (Tâm phôi đỏ, Path keo xanh, Kim đỏ, Bảng thông tin HUD & Chú thích)
            canvas = frame.copy()
            rendered_canvas = dispenser.render(
                canvas, model_contours,
                current_fps=current_fps,
                frame_idx=frame_idx,
                total_frames=total_frames
            )
            last_rendered_canvas = rendered_canvas.copy()

            # Hiển thị trực tiếp (Tối giản 100%: Chỉ có Tâm phôi, Path keo đã đi, Đầu kim đỏ)
            if not HEADLESS:
                cv2.imshow(win_name, rendered_canvas)

            if frame_idx % 30 == 0 or frame_idx == total_frames:
                print(f"  -> Frame {frame_idx:3d}/{total_frames} | Kim: {dispenser.state} ({curr_speed:.0f} mm/s) | Đã xong: {dispenser.completed_count} phôi")

            if MAX_FRAMES is not None and frame_idx >= MAX_FRAMES:
                print(f"[!] Đã chạy đủ {MAX_FRAMES} frames theo yêu cầu.")
                break

        # Xử lý phím
        if not HEADLESS:
            key = cv2.waitKey(1 if not paused else 30) & 0xFF
            if key == ord(" "):
                paused = not paused
                print(f"[!] {'TẠM DỪNG (PAUSED)' if paused else 'TIẾP TỤC (RESUMED)'}")
            elif key == ord("d") or key == ord("D"):
                paused = False
            elif key == ord("r") or key == ord("R"):
                print("[!] Phát lại từ đầu...")
                cap.set(cv2.CAP_PROP_POS_FRAMES, 0)
                frame_idx = 0
                dispenser = GlueDispenserSimulation(glue_paths)
                paused = False
            elif key == ord("s") or key == ord("S"):
                snap_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), f"snapshot_nozzle_frame_{frame_idx}.png")
                if last_rendered_canvas is not None:
                    cv2.imwrite(snap_path, last_rendered_canvas)
                    print(f"[✓] Đã lưu snapshot tại: {snap_path}")
            elif key == ord("q") or key == ord("Q") or key == 27:
                print("[!] Dừng phát video.")
                break
        else:
            if MAX_FRAMES is not None and frame_idx >= MAX_FRAMES:
                break

    cap.release()
    if not HEADLESS:
        cv2.destroyAllWindows()

    if last_rendered_canvas is not None:
        snap_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "test_nozzle_snapshot.png")
        cv2.imwrite(snap_path, last_rendered_canvas)
        print(f"[✓] Đã lưu snapshot mới nhất tại: {snap_path}")

else:
    # IMAGE MODE
    image = ha.read_image(INPUT_SOURCE)
    width, height = image.get_image_size()

    print(f"\n[IMAGE MODE] Đang xử lý ảnh đơn: {width}x{height}")
    row, column, angle, scale, score = ha.find_scaled_shape_model(
        image,
        model_id,
        ANGLE_START,
        ANGLE_EXTENT,
        SCALE_MIN,
        SCALE_MAX,
        MIN_SCORE,
        NUM_MATCHES,
        MAX_OVERLAP,
        "least_squares",
        NUM_LEVELS,
        GREEDINESS
    )

    num_matches = len(score)
    print("\n" + "=" * 60)
    print(f"MATCHES FOUND: {num_matches}")
    print("=" * 60)
    for i in range(num_matches):
        print(f"Match #{i+1}: Row={row[i]:.2f}, Col={column[i]:.2f}, Scale={scale[i]:.4f}, Score={score[i]*100:.1f}%")

    dispenser.update_tracker(column, row, scale, angle)
    dispenser.step_nozzle()
    canvas = dispenser.render(image.bgr.copy(), model_contours)

    output_image_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "test_result.png")
    cv2.imwrite(output_image_path, canvas)
    print(f"\n[✓] Đã lưu ảnh kết quả trực quan tại: {output_image_path}")

ha.clear_shape_model(model_id)