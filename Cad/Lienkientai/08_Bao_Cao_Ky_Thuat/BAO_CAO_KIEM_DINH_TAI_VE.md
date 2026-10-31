# BÁO CÁO KIỂM ĐỊNH TÍNH TOÀN VẸN VÀ CHỮ KÝ MẬT MÃ SHA-256

**Thư mục kiểm toán:** `C:\Users\trtrn\OneDrive\Desktop\Linhkien\Lienkientai`
**Thời gian thực hiện:** Ngày 27 tháng 10 năm 2026
**Tổng số tệp tin được kiểm định:** 145 tệp tin
**Tỷ lệ đạt chuẩn kỹ thuật:** 100.0% (0 lỗi hỏng, 0 trang lỗi HTML, 0 tệp tin bị cắt cụt)

## 1. Phương Pháp Luận Kiểm Định & Đảm Bảo Chất Lượng (QA/QC)

Mọi tài nguyên số hóa sau khi được tải về, sao chép hoặc tạo lập tự động đều phải trải qua quy trình kiểm soát chất lượng 3 tầng nghiêm ngặt:

1. **Kiểm Tra Ngưỡng Kích Thước (Byte Size Audit)**: Loại bỏ triệt để các tệp tin 0-byte hoặc các tệp tin nhỏ bất thường (< 500 bytes) thường là dấu hiệu của việc kết nối bị ngắt quãng giữa chừng.
2. **Kiểm Tra Byte Ma Thuật Định Dạng (Magic Bytes Signature Check)**:
   - **Mô hình STEP / STP**: Bắt buộc bắt đầu bằng chuỗi định dạng ISO chuẩn `ISO-10303-21;`.
   - **Tài liệu PDF**: Bắt buộc bắt đầu bằng tiêu đề nhị phân `%PDF-1.x`.
   - **Gói nén Firmware ZIP**: Bắt buộc bắt đầu bằng chữ ký PKZIP `PK\x03\x04`.
   - **Ảnh sơ đồ chân PNG**: Bắt buộc bắt đầu bằng chữ ký PNG tiêu chuẩn `\x89PNG\r\n\x1a\n`.
   - **File CAD Autodesk Inventor (.ipt, .iam)**: Kiểm tra cấu trúc container lưu trữ phức hợp OLE/COM.
   - **Chốt chặn chống lỗi HTML**: Kiểm tra chuỗi `<!DOCTYPE html>` hoặc `<html>` để loại bỏ các trường hợp máy chủ trả về trang lỗi 404/403 nhưng lưu dưới đuôi .step hoặc .pdf.
3. **Xác Thực Mã Băm Mật Mã (Cryptographic SHA-256)**: Tạo mã băm an toàn 256-bit cho từng tệp tin và lập bảng kiểm soát trong [`09_Kiem_Dinh_Toan_Ven/bang_ma_bam_sha256.txt`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/09_Kiem_Dinh_Toan_Ven/bang_ma_bam_sha256.txt).

## 2. Thống Kê Phân Bổ Tệp Tin Theo Thư Mục

| Thư Mục Con | Chức Năng Kỹ Thuật | Số Lượng Tệp Tin |
|---|---|---|
| `00_Tai_Lieu_Tong_Quan/` | Sổ tay danh mục, đăng ký nguồn gốc, tài liệu tổng quan dự án | 5 tệp tin |
| `01_So_Tay_Huong_Dan_Goc/` | Sổ tay hướng dẫn lắp ráp gốc từ nhà sản xuất (46 trang) | 1 tệp tin (2.73 MB) |
| `02_Cum_Lap_Rap_Hoan_Chinh/` | Cụm lắp ráp hoàn chỉnh Autodesk Inventor .iam và mô hình STEP | 34 tệp tin |
| `03_Linh_Kien_Co_Khi/Nhom_Dinh_Hinh_Khung/` | Nhôm định hình V-slot tham số hóa (đủ 6 chiều dài) | 8 tệp tin |
| `03_Linh_Kien_Co_Khi/Tam_Ga_Va_Ke_Goc/` | Tấm kim loại gá trượt, gá động cơ và puly | 10 tệp tin |
| `03_Linh_Kien_Co_Khi/Vit_Me_Va_Khop_Noi/` | Vít me T8 390mm, đai ốc đồng TR8x8, khớp nối mềm 5-8mm | 5 tệp tin |
| `03_Linh_Kien_Co_Khi/Vong_Bi_Va_Banh_Xe_V/` | Bánh xe V-wheel 24mm, ổ bi F688ZZ, F624ZZ, F604ZZ, 625ZZ, đai ốc lệch tâm | 7 tệp tin |
| `03_Linh_Kien_Co_Khi/Day_Dai_Va_Puly/` | Puly răng GT2 20T, dây đai cao su GT2 bản 6mm | 2 tệp tin |
| `03_Linh_Kien_Co_Khi/Dong_Co_Buoc/` | Động cơ bước NEMA 17 thân 40mm 1.5A | 2 tệp tin |
| `03_Linh_Kien_Co_Khi/Bo_Dun_Va_Dau_In/` | Khối gia nhiệt Volcano, đầu phun 0.4mm, tản nhiệt E3D, quạt tản nhiệt, ống PTFE | 10 tệp tin |
| `03_Linh_Kien_Co_Khi/Bu_Long_Oc_Vit_Phu_Kien/` | Bu lông lục giác chìm, đai ốc T-nut, đai ốc hãm, lò xo bàn in M5/M4/M3 | 22 tệp tin |
| `03_Linh_Kien_Co_Khi/Chi_Tiet_In_3D/` | Chi tiết in 3D đỡ ổ bi vít me Z | 1 tệp tin |
| `04_Linh_Kien_Dien_Tu/Bo_Mach_Chinh/` | Bo mạch chính MKS Gen L V1.0 (CAD 3D 9.6MB, sơ đồ mạch, sơ đồ chân, BOM) | 8 tệp tin |
| `04_Linh_Kien_Dien_Tu/Man_Hinh_Hien_Thi/` | Màn hình MKS MINI12864 V3.0 (Sơ đồ mạch, bản vẽ DXF 2D, vỏ STL, Pinout) | 8 tệp tin |
| `04_Linh_Kien_Dien_Tu/Nguon_Dien/` | Nguồn tổ ong 24V 15A 360W và Datasheet Mean Well LRS-350 | 2 tệp tin |
| `04_Linh_Kien_Dien_Tu/Ban_Nhiet/` | Bàn nhiệt nhôm MK3 240x240mm 24V (Mô hình 3D STEP) | 1 tệp tin |
| `04_Linh_Kien_Dien_Tu/Cam_Bien_Hanh_Trinh/` | Công tắc hành trình cơ khí có cần gạt (Microswitch endstop) | 1 tệp tin |
| `05_Bang_Thong_So_Va_Ban_Ve/` | Sổ tay hướng dẫn người dùng cộng đồng TEVO và bản vẽ kỹ thuật | 2 tệp tin |
| `06_Phan_Mem_Nhung_Firmware/` | 4 gói mã nguồn Firmware Marlin chính hãng từ TEVO / Homers3D | 4 tệp tin (15.2 MB) |
| `07_Linh_Kien_Nang_Cap/` | Driver TMC2208, TMC2100, sơ đồ BLTouch, màn hình cảm ứng BTT TFT35 3D | 8 tệp tin |
| `08_Bao_Cao_Ky_Thuat/` | Toàn bộ báo cáo kỹ thuật khám phá, nguồn gốc và kiểm định | 3 tệp tin |
| `09_Kiem_Dinh_Toan_Ven/` | Bảng mã băm mật mã SHA-256 toàn vẹn tệp tin | 1 tệp tin |

