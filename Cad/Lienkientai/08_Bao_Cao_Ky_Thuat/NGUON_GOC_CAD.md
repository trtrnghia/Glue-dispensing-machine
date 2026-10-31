# SỔ ĐĂNG KÝ NGUỒN GỐC TÀI NGUYÊN CAD & BẢN QUYỀN KỸ THUẬT

Sổ đăng ký này cung cấp toàn bộ xuất xứ, quyền sở hữu trí tuệ, giấy phép phần mềm/phần cứng mở và phân loại kỹ thuật cho từng tài nguyên số hóa của dự án máy in 3D **TEVO Tarantula Pro**.

## 1. Phương Pháp Luận Phân Loại Tài Nguyên

- **Mô hình OEM gốc (Official OEM)**: Các tệp tin kỹ thuật gốc từ nhà sản xuất thiết bị gốc (TEVO / Homers3D cho máy in và firmware, Makerbase cho bo mạch MKS Gen L và màn hình LCD MKS MINI12864, Mean Well cho bộ nguồn).
- **Phần cứng mã nguồn mở tiêu chuẩn (Standard OSHW)**: Các mô hình 3D CAD chuẩn xác từ các dự án mã nguồn mở uy tín (OpenBuilds, Creality Open Hardware Ender-3, RepRap, Prusa Research) đại diện cho các linh kiện quy chuẩn công nghiệp (thanh nhôm định hình V-slot, động cơ bước NEMA 17, vít me T8, ổ bi có vành, bu lông ốc vít tiêu chuẩn DIN/ISO).
- **Mô hình khối rắn tham số chuẩn xác (Exact Parametric Solids)**: Các mô hình 3D Solid STEP được tạo bằng thuật toán chuyển đổi tọa độ tuyến tính dọc trục trung hòa, giữ nguyên vẹn 100% hình học rãnh V 90 độ, gân tăng cứng bên trong và lỗ ren định tâm.
- **Bản nâng cấp kiểm định chính thức (Verified Upgrades)**: Hồ sơ kỹ thuật chính hãng của các bản nâng cấp được ghi rõ trong sổ tay lắp ráp (BigTreeTech TMC2208 V3.0, Watterott TMC2100, Antclabs BLTouch, BigTreeTech TFT35 V3.0).

## 2. Bảng Tra Cứu Kho Mã Nguồn & Tổ Chức Phát Hành Upstream

| Tổ Chức / Kho Nguồn | Mô Tả Kỹ Thuật | Giấy Phép Bản Quyền | Đường Dẫn Tham Chiếu |
|---|---|---|---|
| **Makerbase** (`makerbase-mks/MKS-GEN_L`) | Sơ đồ nguyên lý, kích thước cơ khí, sơ đồ chân, bảng BOM MKS Gen L V1.0 | Phần cứng mở (GPL/CC) | `https://github.com/makerbase-mks/MKS-GEN_L` |
| **Makerbase** (`makerbase-mks/MKS-MINI12864-V3`) | Sơ đồ nguyên lý, bản vẽ 2D DXF, mô hình STL vỏ hộp, sơ đồ chân LCD MINI12864 | Phần cứng mở (GPL/CC) | `https://github.com/makerbase-mks/MKS-MINI12864-V3` |
| **Homers3D / TEVO** (`Homers3D/Tarantula-pro`) | Gói mã nguồn Firmware Marlin gốc xuất xưởng 2019 và 3 cấu hình nâng cấp | GPL v3 | `https://github.com/Homers3D/Tarantula-pro` |
| **Creality Open Hardware** (`Creality3DPrinting/Ender-3`) | Thư viện 3D STEP cơ khí chuẩn (nhôm V-slot, bàn nhiệt, nguồn, động cơ, ốc vít) | GPL v3 | `https://github.com/Creality3DPrinting/Ender-3` |
| **BigTreeTech** (`bigtreetech/BIGTREETECH-TMC2208-V3.0`) | Sổ tay hướng dẫn sử dụng, sơ đồ mạch driver siêu êm TMC2208 V3.0 | Phần cứng mở | `https://github.com/bigtreetech/BIGTREETECH-TMC2208-V3.0` |
| **BigTreeTech** (`bigtreetech/BIGTREETECH-TouchScreenHardware`) | Mô hình 3D STEP màn hình cảm ứng màu TFT35 V3.0 và bản vẽ kích thước | Phần cứng mở | `https://github.com/bigtreetech/BIGTREETECH-TouchScreenHardware` |
| **Watterott electronic** (`watterott/SilentStepStick`) | Sơ đồ phần cứng gốc tác giả của SilentStepStick TMC2100 và TMC2208 | CERN OHL 1.2 | `https://github.com/watterott/SilentStepStick` |
| **Mean Well Enterprises** | Bảng thông số kỹ thuật chính hãng bộ nguồn tổ ong LRS-350-24 | Tài liệu kỹ thuật nhà sản xuất | `https://www.meanwell.com/Upload/PDF/LRS-350/` |
| **Cộng Đồng TEVO** (`bdwalker1/TevoTarantulaOG_Files`) | Sổ tay người dùng cộng đồng, hướng dẫn lắp ráp, cân bàn tự động | Truy cập mở / CC | `https://github.com/bdwalker1/TevoTarantulaOG_Files` |
| **Thư Viện Nội Bộ Dự Án** | Cụm lắp ráp Autodesk Inventor `.iam` / `.ipt` và STEP kiểm định trục X | Creative Commons BY-SA | Không gian làm việc cục bộ |

## 3. Xem Bảng Đăng Ký Chi Tiết Dạng Bảng

Bảng tính dạng máy đọc chi tiết được lưu trữ tại: [`00_Tai_Lieu_Tong_Quan/so_dang_ky_nguon_goc.csv`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/00_Tai_Lieu_Tong_Quan/so_dang_ky_nguon_goc.csv).
