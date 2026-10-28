# HƯỚNG DẪN KỸ THUẬT: HALCON SHAPE-BASED MATCHING VỚI CAD VECTOR (XLD)

## 1. Tổng Quan
Gói dữ liệu này được xuất tự động từ phần mềm **GlueApplyDesktop** theo **Phương pháp CAD Matching chuẩn công nghiệp của MVTec Halcon**.

- **Mã phôi:** `glue_dispense_job`
- **File CAD Vector:** `glue_dispense_job_back_template_model.dxf` (AutoCAD DXF R12 / XLD)
- **Độ phân giải thị giác:** `5.00 px/mm`
- **Kích thước vùng CAD:** `[-49.99, 49.99] × [-49.95, 50.00] mm`

---

## 2. Vì Sao Phương Pháp Này Đạt Độ Chính Xác Hoàn Hảo?
1. **Độ chính xác Sub-pixel (1/50 pixel):** Mô hình CAD được lưu dạng vector giải tích toán học (Circle, Arc, Polyline), không bị giới hạn bởi độ phân giải pixel hay răng cưa.
2. **Không có hiện tượng cạnh kép (Double-edge):** Không qua bước raster hóa tạo nét vẽ trắng đè lên xám.
3. **Bất biến trước ánh sáng:** Sử dụng tham số `ignore_local_polarity`, thuật toán chỉ tìm kiếm đường biên cơ học của phôi mà không phụ thuộc vào hướng bóng đổ hay cường độ đèn LED.

---

## 3. Mã Nguồn Halcon HDevelop Mẫu (Chỉ 4 Dòng Lệnh)

```halcon
* Bước 1: Nạp file DXF trực tiếp vào Halcon XLD Contours
read_contour_xld_dxf (CADContours, 'glue_dispense_job_back_template_model.dxf', [], [], DxfStatus)

* Bước 2: Tạo Shape Model từ CAD XLD
create_shape_model_xld (CADContours, 'auto', -rad(180), rad(360), 'auto', 'auto', 'ignore_local_polarity', 5, ModelID)

* Bước 3: Tìm kiếm phôi trên ảnh Camera
find_shape_model (ImageCamera, ModelID, -rad(180), rad(360), 0.70, 1, 0.5, 'least_squares', 0, 0.9, Row, Column, Angle, Score)

* Bước 4: Hiển thị kết quả
dev_display_shape_matching_results (ModelID, 'green', Row, Column, Angle, 1, 1, 0)
```

---

## 4. Chuyển Đổi Tọa Độ Cho Robot Bơm Keo
Sau khi Halcon tìm được vị trí phôi `(Row, Column, Angle)`:
1. Sử dụng ma trận biến đổi afin 2D `hom_mat2d_identity`, `hom_mat2d_rotate`, `hom_mat2d_translate`.
2. Nạp file `glue_paths.json` hoặc `glue_paths.csv` được xuất kèm.
3. Biến đổi từng điểm tọa độ $(X_{\text{cad}}, Y_{\text{cad}})$ sang tọa độ làm việc thực tế của Robot.
