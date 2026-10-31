# -*- coding: utf-8 -*-
"""
Script vẽ các sơ đồ Pipeline và Lưu đồ thuật toán chuyên sâu cho đồ án GLUE01.
Xuất ảnh độ phân giải cao 300 DPI để chèn trực tiếp vào tài liệu Word (.docx).
"""

import matplotlib.pyplot as plt
import matplotlib.patches as patches
import os

# Xác định đường dẫn thư mục diagrams động trong docs/
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DOCS_DIR = os.path.dirname(SCRIPT_DIR)
OUTPUT_DIR = os.path.join(DOCS_DIR, "diagrams")
os.makedirs(OUTPUT_DIR, exist_ok=True)

# -------------------------------------------------------------------
# 1. SƠ ĐỒ PIPELINE TOÀN BỘ HỆ THỐNG GLUE01 (pipeline_system_architecture.png)
# -------------------------------------------------------------------
def create_pipeline_diagram():
    fig, ax = plt.subplots(figsize=(14, 8), dpi=300)
    ax.set_xlim(0, 14)
    ax.set_ylim(0, 8)
    ax.axis("off")

    # Background canvas
    fig.patch.set_facecolor("#FFFFFF")
    ax.set_facecolor("#FFFFFF")

    # Title
    ax.text(7, 7.6, "END-TO-END PIPELINE ARCHITECTURE: VISION-GUIDED DISPENSING (PROJECT GLUE01)",
            ha="center", va="center", fontsize=14, fontweight="bold", color="#0F172A", fontfamily="sans-serif")
    ax.text(7, 7.25, "He thong dieu khien tu dong hoa bom keo tren bang chuyen toc do cao: Vision -> Motion -> Zero G-code Streaming",
            ha="center", va="center", fontsize=10, style="italic", color="#475569")

    # 5 Major Pipeline Blocks
    blocks = [
        {"id": 1, "x": 0.5, "y": 2.2, "w": 2.2, "h": 4.5, "title": "BLOCK 1: INPUT DATA\n(CAD & JOB PACKAGE)", "bg": "#F8FAFC", "border": "#64748B", "hdr_bg": "#334155",
         "items": ["• File CAD phoi (*.dxf)\n  Lop CAD_CONTOURS\n  Tam goc (0, 0) mm",
                   "• File quy dao (*.json)\n  70 diem toa do tron\n  Ban kinh R = 47.5 mm\n  Feed rate: 22380 mm/min",
                   "• Trich xuat mau XLD\n  Goc pha theta = 0 rad"]},
        
        {"id": 2, "x": 3.1, "y": 2.2, "w": 2.4, "h": 4.5, "title": "BLOCK 2: COMPUTER VISION\n(SUBPIXEL MATCHING)", "bg": "#F0FDF4", "border": "#16A34A", "hdr_bg": "#15803D",
         "items": ["• Camera Frame 1080p @ 30fps",
                   "• Trich xuat bien Sobel\n  Vector gradient d(x,y)\n  Ignore local polarity",
                   "• Kim tu thap anh (4 cap)\n  Quet tho -> Tinh chinh\n  Noi suy Taylor duoi pixel",
                   "• Multi-Object Tracker\n  Bu van toc bang tai (-4.2px)\n  Loc phoi ma (cx < 40px)",
                   "• Output: Pose (x, y, theta, s)"]},

        {"id": 3, "x": 5.9, "y": 2.2, "w": 2.4, "h": 4.5, "title": "BLOCK 3: MOTION PLANNER\n(SINGLE NOZZLE FSM)", "bg": "#EFF6FF", "border": "#2563EB", "hdr_bg": "#1D4ED8",
         "items": ["• Single Nozzle Strategy:\n  Uu tien phoi Phai qua Trai",
                   "• Diem bat dau bom keo:\n  Cuc phai: (cx + R, cy)",
                   "• FSM State Machine:\n  - IDLE: Cho phoi cx > 350\n  - TRAVELING: G0 1000 mm/s\n  - DISPENSING: G1 373 mm/s\n  - COMPLETED: Xong 70 diem",
                   "• Bu chuyen dong bang tai:\n  V_nozzle = V_circle + V_conv"]},

        {"id": 4, "x": 8.7, "y": 2.2, "w": 2.4, "h": 4.5, "title": "BLOCK 4: ZERO G-CODE\n(STREAMING ENGINE)", "bg": "#FFFBEB", "border": "#D97706", "hdr_bg": "#B45309",
         "items": ["• Bien doi he toa do 5 cap:\n  CAD -> Tpl -> Cam -> Work -> Robot",
                   "• Hand-Eye Homography H",
                   "• Sinh tap RobotPoint:\n  x, y, z (64-bit float)\n  feed_rate, valve, dwell_ms",
                   "• Thread-safe Ring Buffer\n  Dung luong 64K diem",
                   "• Binary Packet Encoder:\n  Goi tin 36B + ma CRC-16\n  Stream toc do 1.000 Hz"]},

        {"id": 5, "x": 11.5, "y": 2.2, "w": 2.0, "h": 4.5, "title": "BLOCK 5: EXECUTION\n(ACTUATORS & HMI)", "bg": "#FDF2F8", "border": "#DB2777", "hdr_bg": "#BE185D",
         "items": ["• Controller / Marlin MCU",
                   "• Dong co buoc truc XY\n  Driver Leadshine DM542",
                   "• Van khi nen dinh luong\n  Mo/dong tre 18-22ms",
                   "• Bang chuyen lien tuc",
                   "• Giao dien HMI HUD:\n  Tam do, Nozzle do-trang\n  Path xanh, Bar tien do"]}
    ]

    for b in blocks:
        # Box background
        rect = patches.FancyBboxPatch((b["x"], b["y"]), b["w"], b["h"], boxstyle="round,pad=0.08,rounding_size=0.15",
                                      facecolor=b["bg"], edgecolor=b["border"], linewidth=1.8)
        ax.add_patch(rect)
        # Header box
        hdr_rect = patches.FancyBboxPatch((b["x"], b["y"] + b["h"] - 0.75), b["w"], 0.75,
                                          boxstyle="round,pad=0.04,rounding_size=0.1",
                                          facecolor=b["hdr_bg"], edgecolor=b["border"], linewidth=1.2)
        ax.add_patch(hdr_rect)
        ax.text(b["x"] + b["w"]/2, b["y"] + b["h"] - 0.38, b["title"],
                ha="center", va="center", fontsize=8.5, fontweight="bold", color="#FFFFFF", fontfamily="sans-serif")
        
        # Content
        curr_y = b["y"] + b["h"] - 0.95
        for item in b["items"]:
            ax.text(b["x"] + 0.12, curr_y, item, ha="left", va="top", fontsize=7.8, color="#1E293B", fontfamily="sans-serif")
            curr_y -= 0.85

    # Connectors between blocks
    arrows = [
        ((2.7, 4.45), (3.1, 4.45)),
        ((5.5, 4.45), (5.9, 4.45)),
        ((8.3, 4.45), (8.7, 4.45)),
        ((11.1, 4.45), (11.5, 4.45)),
    ]
    for p1, p2 in arrows:
        ax.annotate("", xy=p2, xytext=p1,
                    arrowprops=dict(arrowstyle="-|>", lw=2.5, color="#0F172A", mutation_scale=18))

    # Bottom Feedback / Real-time Loop indicator
    ax.annotate("", xy=(1.6, 1.3), xytext=(12.5, 1.3),
                arrowprops=dict(arrowstyle="-|>", lw=2.0, color="#2563EB", mutation_scale=15, linestyle="--"))
    ax.text(7.0, 1.5, "Chu trinh phan hoi khep kin thoi gian thuc (Real-time Closed-loop): Vision 30 FPS <---> Motion Streaming 1.000 Hz",
            ha="center", va="center", fontsize=9, fontweight="bold", color="#1E40AF",
            bbox=dict(boxstyle="round,pad=0.4", facecolor="#DBEAFE", edgecolor="#93C5FD", lw=1.2))

    plt.tight_layout()
    out_file = os.path.join(OUTPUT_DIR, "pipeline_system_architecture.png")
    plt.savefig(out_file, dpi=300)
    plt.close()
    print("Created:", out_file)


# -------------------------------------------------------------------
# 2. LƯU ĐỒ THUẬT TOÁN THỊ GIÁC MÁY TÍNH (algorithm_vision_flowchart.png)
# -------------------------------------------------------------------
def create_vision_flowchart():
    fig, ax = plt.subplots(figsize=(12, 10), dpi=300)
    ax.set_xlim(0, 12)
    ax.set_ylim(0, 10)
    ax.axis("off")

    fig.patch.set_facecolor("#FFFFFF")
    ax.set_facecolor("#FFFFFF")

    ax.text(6, 9.6, "LUU DO THUAT TOAN SUBPIXEL SHAPE MATCHING & CONVEYOR TRACKING",
            ha="center", va="center", fontsize=13, fontweight="bold", color="#0F172A")

    steps = [
        {"x": 4.5, "y": 8.7, "w": 3.0, "h": 0.6, "text": "Camera Frame (1080p @ 30 FPS)", "bg": "#F1F5F9", "bd": "#475569"},
        {"x": 4.0, "y": 7.7, "w": 4.0, "h": 0.65, "text": "Trích xuất biên Sobel & Chuẩn hóa Vector d(x,y)", "bg": "#E0F2FE", "bd": "#0284C7"},
        {"x": 3.5, "y": 6.6, "w": 5.0, "h": 0.7, "text": "Xây dựng Kim tự tháp ảnh 4 mức (Pyramid Levels = 4)", "bg": "#E0F2FE", "bd": "#0284C7"},
        {"x": 3.0, "y": 5.4, "w": 6.0, "h": 0.8, "text": "Level 4 (Giảm mẫu 1/8): Quét thô góc xoay (-pi..+pi, bước 6 deg)\nVà tỉ lệ scale (0.7..1.2, bước 0.05). Lọc điểm Score < 0.5", "bg": "#FEF3C7", "bd": "#D97706"},
        {"x": 3.2, "y": 4.2, "w": 5.6, "h": 0.8, "text": "Level 1 (Ảnh gốc): Tinh chỉnh vị trí cực đại dưới pixel\nBằng ma trận Hessian & khai triển chuỗi Taylor bậc 2", "bg": "#DCFCE7", "bd": "#16A34A"},
        {"x": 2.5, "y": 3.0, "w": 7.0, "h": 0.8, "text": "Multi-Object Tracker: Dự đoán x_pred = x - 4.2 px (vận tốc băng tải)\nGhép cặp khoảng cách Euclidean R_gate = 45 px với các phôi hiện hữu", "bg": "#EDE9FE", "bd": "#7C3AED"},
        {"x": 2.0, "y": 1.7, "w": 8.0, "h": 0.85, "text": "Lọc biên an toàn & Khóa cứng hình học:\n- Phôi ra mép cx < 40 px hoặc misses >= 3 -> Xóa tức thì khỏi bộ nhớ (Xóa phôi ma)\n- Phôi hợp lệ: Tính tọa độ keo trực tiếp từ (cx, cy, angle) -> Đồng tâm 100%", "bg": "#FCE7F3", "bd": "#DB2777"},
        {"x": 3.5, "y": 0.6, "w": 5.0, "h": 0.6, "text": "Xuất tập hợp Pose phôi (cx, cy, theta, scale) sang Bộ điều phối kim", "bg": "#15803D", "bd": "#14532D", "tc": "#FFFFFF"}
    ]

    for s in steps:
        tc = s.get("tc", "#0F172A")
        rect = patches.FancyBboxPatch((s["x"], s["y"]), s["w"], s["h"], boxstyle="round,pad=0.05,rounding_size=0.1",
                                      facecolor=s["bg"], edgecolor=s["bd"], linewidth=1.5)
        ax.add_patch(rect)
        ax.text(s["x"] + s["w"]/2, s["y"] + s["h"]/2, s["text"],
                ha="center", va="center", fontsize=8.5, fontweight="bold", color=tc, multialignment="center")

    # Connectors
    for i in range(len(steps) - 1):
        p1 = (6.0, steps[i]["y"])
        p2 = (6.0, steps[i+1]["y"] + steps[i+1]["h"])
        ax.annotate("", xy=p2, xytext=p1,
                    arrowprops=dict(arrowstyle="-|>", lw=2.0, color="#1E293B", mutation_scale=14))

    plt.tight_layout()
    out_file = os.path.join(OUTPUT_DIR, "algorithm_vision_flowchart.png")
    plt.savefig(out_file, dpi=300)
    plt.close()
    print("Created:", out_file)


# -------------------------------------------------------------------
# 3. LƯU ĐỒ ĐIỀU PHỐI KIM BƠM KEO VÀ FSM (algorithm_motion_fsm.png)
# -------------------------------------------------------------------
def create_motion_fsm_diagram():
    fig, ax = plt.subplots(figsize=(13, 8), dpi=300)
    ax.set_xlim(0, 13)
    ax.set_ylim(0, 8)
    ax.axis("off")

    fig.patch.set_facecolor("#FFFFFF")
    ax.set_facecolor("#FFFFFF")

    ax.text(6.5, 7.6, "LUU DO THUAT TOAN DIEU PHOI KIM DON (FSM & RIGHT-TO-LEFT SCHEDULING)",
            ha="center", va="center", fontsize=13, fontweight="bold", color="#0F172A")

    # FSM State Nodes
    fsm_nodes = [
        {"name": "TRẠNG THÁI: IDLE\n(CHỜ PHÔI)", "x": 1.0, "y": 4.2, "w": 2.8, "h": 1.6, "bg": "#F1F5F9", "bd": "#475569",
         "desc": "Kim dừng ở vị trí tối ưu\nQuét hàng đợi phôi PENDING\nChọn phôi có cx lớn nhất (Phải qua Trái)"},
        
        {"name": "TRẠNG THÁI: TRAVELING\n(CHẠY G0 TIẾP CẬN)", "x": 5.1, "y": 4.2, "w": 3.0, "h": 1.6, "bg": "#FEF3C7", "bd": "#D97706",
         "desc": "Vận tốc G0 = 1000 mm/s (F60000)\nBay đến điểm đón bên phải tâm phôi:\nX_start = cx + R, Y_start = cy\nVan keo đóng (Valve = OFF)"},

        {"name": "TRẠNG THÁI: DISPENSING\n(BƠM KEO G1 ĐỒNG BỘ)", "x": 9.2, "y": 4.2, "w": 3.0, "h": 1.6, "bg": "#DCFCE7", "bd": "#16A34A",
         "desc": "Kích hoạt van keo mở (Valve = ON)\nVận tốc G1 = 373 mm/s (F22380)\nNội suy 70 điểm vòng tròn (24 frames)\nĐồng thời bù trôi băng tải -4.2px/frame"}
    ]

    for n in fsm_nodes:
        rect = patches.FancyBboxPatch((n["x"], n["y"]), n["w"], n["h"], boxstyle="round,pad=0.08,rounding_size=0.15",
                                      facecolor=n["bg"], edgecolor=n["bd"], linewidth=2.0)
        ax.add_patch(rect)
        ax.text(n["x"] + n["w"]/2, n["y"] + n["h"] - 0.4, n["name"],
                ha="center", va="center", fontsize=9.5, fontweight="bold", color="#0F172A")
        ax.text(n["x"] + n["w"]/2, n["y"] + 0.45, n["desc"],
                ha="center", va="center", fontsize=7.8, color="#334155", multialignment="center")

    # Transitions
    # IDLE -> TRAVELING
    ax.annotate("", xy=(5.1, 5.0), xytext=(3.8, 5.0),
                arrowprops=dict(arrowstyle="-|>", lw=2.2, color="#2563EB", mutation_scale=16))
    ax.text(4.45, 5.3, "Có phôi cx > 350 px\nPhôi cực phải", ha="center", va="bottom", fontsize=8, color="#1D4ED8", fontweight="bold")

    # TRAVELING -> DISPENSING
    ax.annotate("", xy=(9.2, 5.0), xytext=(8.1, 5.0),
                arrowprops=dict(arrowstyle="-|>", lw=2.2, color="#16A34A", mutation_scale=16))
    ax.text(8.65, 5.3, "Đã đến điểm đón\nKhoảng cách d <= step", ha="center", va="bottom", fontsize=8, color="#15803D", fontweight="bold")

    # DISPENSING -> IDLE (Completed loop)
    ax.annotate("", xy=(2.4, 4.2), xytext=(10.7, 4.2),
                arrowprops=dict(arrowstyle="-|>", lw=2.2, color="#7C3AED", mutation_scale=16,
                                connectionstyle="arc3,rad=0.35"))
    ax.text(6.5, 2.3, "Hoàn thành 70/70 điểm -> Ngắt van keo (Valve = OFF)\nĐánh dấu status = COMPLETED -> Quay lại IDLE chờ phôi tiếp",
            ha="center", va="center", fontsize=8.5, fontweight="bold", color="#6D28D9",
            bbox=dict(boxstyle="round,pad=0.3", facecolor="#F3E8FF", edgecolor="#C4B5FD", lw=1.2))

    # Safety Abort condition
    ax.annotate("", xy=(2.4, 5.8), xytext=(6.6, 5.8),
                arrowprops=dict(arrowstyle="-|>", lw=1.8, color="#DC2626", mutation_scale=14,
                                connectionstyle="arc3,rad=-0.25", linestyle="--"))
    ax.text(4.5, 6.7, "Phôi bị trôi quá cx < 200 px hoặc mất dấu misses >= 3 -> Hủy bỏ, về IDLE",
            ha="center", va="center", fontsize=8, color="#B91C1C", style="italic")

    plt.tight_layout()
    out_file = os.path.join(OUTPUT_DIR, "algorithm_motion_fsm.png")
    plt.savefig(out_file, dpi=300)
    plt.close()
    print("Created:", out_file)


if __name__ == "__main__":
    create_pipeline_diagram()
    create_vision_flowchart()
    create_motion_fsm_diagram()

