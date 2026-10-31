# GLUE01 — Hệ Thống Máy Tra Keo Tự Động Kết Hợp Thị Giác Máy Tính
> **Vision-Guided Automatic Glue Dispensing Machine**  
> *Đồ Án Tốt Nghiệp Kỹ Thuật Cơ Điện Tử — Đại Học Bách Khoa Hà Nội*

---

## 📌 1. Giới Thiệu Dự Án

**GLUE01** là hệ thống máy tra keo công nghiệp tự động 3 trục (X-Y-Z Gantry) tích hợp camera công nghiệp và thị giác máy tính thông minh:
* **Nhận diện & Định vị tự động:** Sử dụng camera thị giác máy tính nhận diện sản phẩm trên băng tải/bàn gá, xác định vị trí $(x, y)$ và góc xoay $(\theta)$ với độ chính xác sub-pixel.
* **Quy hoạch quỹ đạo thông minh (Path Planning):** Tự động bù sai lệch góc và dịch chuyển quỹ đạo bơm keo theo biên dạng phôi thực tế.
* **Điều khiển chuyển động chính xác:** Firmware nhúng dựa trên nền tảng Marlin điều khiển chính xác các trục động cơ bước và cụm van đùn keo trục vít (Auger Valve).
* **Giao diện người dùng hiện đại:** Ứng dụng Desktop (C++/Qt) trực quan giúp nạp công thức (Job/Recipe), quản lý camera, hiệu chuẩn tọa độ Camera-Robot và điều khiển vận hành.

---

## 🏗️ 2. Kiến Trúc Hệ Thống (4 Tầng)

```
┌─────────────────────────────────────────────────────────────┐
│ 1. TẦNG GIAO DIỆN & ĐIỀU KHIỂN (GlueApplyDesktop - C++/Qt)   │
│    - Giám sát Camera, Quản lý Recipe, Điều phối FSM         │
└──────────────────────────────┬──────────────────────────────┘
                               │ IPC / Serial
┌──────────────────────────────▼──────────────────────────────┐
│ 2. TẦNG THỊ GIÁC & QUY HOẠCH QUỸ ĐẠO (Matching_Pathplanning) │
│    - Shape-based Matching, Sub-pixel Refinement, G-code Gen │
└──────────────────────────────┬──────────────────────────────┘
                               │ G-code qua UART/USB
┌──────────────────────────────▼──────────────────────────────┐
│ 3. TẦNG ĐIỀU KHIỂN CHUYỂN ĐỘNG NHÚNG (Marlin-2.1.2.5)        │
│    - Nội suy bước X-Y-Z, Điều khiển Động cơ & Van Auger     │
└──────────────────────────────┬──────────────────────────────┘
                               │ Tín hiệu Driver / Cảm biến
┌──────────────────────────────▼──────────────────────────────┐
│ 4. TẦNG CƠ KHÍ & THIẾT BỊ NGOẠI VI (CAD & Hardware)         │
│    - Khung Gantry, Trục trượt Linear Actuators, Camera, LED │
└─────────────────────────────────────────────────────────────┘
```

---

## 📂 3. Cấu Trúc Thư Mục Dự Án Chuẩn Hóa

```
GLUE01/
├── 📂 Cad/                              # Thiết kế Cơ khí 3D (SolidWorks, Inventor, STEP)
│   ├── 📁 Frame_Assembly/               # Cụm khung máy, nhôm định hình, bàn máy
│   ├── 📁 Linear_Actuators_PA1/         # Cụm module trượt dẫn hướng tuyến tính các trục
│   ├── 📁 Components/                   # Động cơ bước Nema, trục vít đùn keo, khớp nối, phôi
│   └── 📁 OldVersions/                  # Bản sao lưu thiết kế
│
├── 📂 docs/                             # Tài liệu đồ án, thuyết minh & sơ đồ kỹ thuật
│   ├── 📄 Do_An_Tot_Nghiep_GLUE01_Dispensing_Machine_Vision.docx # Bản thuyết minh chính thức
│   ├── 📁 diagrams/                     # Sơ đồ kiến trúc hệ thống & lưu đồ giải thuật (300 DPI)
│   ├── 📁 ai-knowledge/                 # Cơ sở tri thức, giải thuật và tài liệu kỹ thuật chi tiết
│   └── 📁 scripts/                      # Bộ công cụ tự động hóa tài liệu & sơ đồ
│       ├── 📄 generate_datn_docx.py     # Script tự động tạo file thuyết minh Word
│       ├── 📄 generate_diagrams.py      # Script tự động vẽ sơ đồ pipeline kiến trúc
│       └── 📄 plot_subpixel_parabola.py # Script mô phỏng & vẽ nội suy Parabol Sub-pixel
│
├── 📂 media/                            # Video demo và tư liệu thử nghiệm hệ thống
│   ├── 📄 conveyor_workpiece_inspection_v1.mp4 # Video thử nghiệm nhận diện phôi trên băng tải (bản 1)
│   └── 📄 conveyor_workpiece_inspection_v2.mp4 # Video thử nghiệm nhận diện phôi trên băng tải (bản 2)
│
├── 📂 source code/                      # Mã nguồn toàn bộ các module phần mềm
│   ├── 📁 GlueApplyDesktop/             # Ứng dụng Desktop GUI điều khiển máy (C++/Qt/CMake)
│   ├── 📁 Matching_Pathplanning/        # Thuật toán Core Vision Matching & Path Planning (C++/CMake)
│   ├── 📁 Marlin-2.1.2.5/               # Firmware điều khiển chuyển động nhúng (PlatformIO/C++)
│   └── 📁 testhalcon/                   # Module thử nghiệm và đo kiểm giải thuật HALCON
│
├── 📄 .gitignore                        # Cấu hình bỏ qua build artifacts, file tạm CAD & Office
├── 📄 auto_push.bat                     # Script đồng bộ Git tự động
├── 📄 source code.code-workspace        # VS Code multi-root workspace
└── 📄 README.md                         # Tài liệu giới thiệu tổng quan dự án
```

---

## ⚙️ 4. Hướng Dẫn Biên Dịch & Vận Hành

### 4.1. Firmware Nhúng (Marlin)
* Sử dụng **VS Code** với extension **PlatformIO**.
* Mở thư mục `source code/Marlin-2.1.2.5/` và chọn board điều khiển tương ứng để build và nạp:
  ```bash
  pio run -e <board_environment> -t upload
  ```

### 4.2. Module Thuật Toán (Matching_Pathplanning)
* Yêu cầu: CMake $\ge 3.16$, C++17, OpenCV.
  ```bash
  cd "source code/Matching_Pathplanning"
  mkdir build && cd build
  cmake .. -DCMAKE_BUILD_TYPE=Release
  cmake --build .
  ```

### 4.3. Ứng Dụng Desktop (GlueApplyDesktop)
* Mở trong VS Code hoặc Qt Creator, cấu hình bộ build CMake và chạy ứng dụng `GlueApplyDesktop.exe`.

---

## 📜 5. Bản Quyền & Tác Giả
* **Đề tài:** Đồ án tốt nghiệp Kỹ thuật Cơ điện tử — ĐHBK Hà Nội.
* Dự án được thiết kế, chế tạo và phát triển toàn diện từ phần cứng cơ khí, mạch điện tử, firmware nhúng đến phần mềm thị giác máy tính thông minh.
