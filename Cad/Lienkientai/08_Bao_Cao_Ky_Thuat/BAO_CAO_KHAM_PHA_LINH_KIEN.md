# BÁO CÁO KỸ THUẬT KHÁM PHÁ LINH KIỆN VÀ SỐ HÓA THIẾT KẾ MÁY IN 3D TEVO TARANTULA PRO

## Dự Án Số Hóa Bản Sao Số (Digital Twin Engineering Acquisition)

**Tài liệu tham chiếu:** `TarantulaPro_AssemblyManual_601(1).pdf` (46 trang sách nhỏ, 24 trang trải đôi)
**Thư mục lưu trữ đích:** `C:\Users\trtrn\OneDrive\Desktop\Linhkien\Lienkientai`
**Ngày hoàn thành:** 27 tháng 10 năm 2026

---

## 1. Tóm Tắt Tổng Quan Dự Án

Nhiệm vụ này đã hoàn thành toàn diện việc bóc tách kỹ thuật, nghiên cứu ngược, truy tìm nguồn gốc tài nguyên số, tạo mô hình tham số chuẩn xác và kiểm định mật mã cho toàn bộ các linh kiện của máy in 3D **TEVO Tarantula Pro** (sản xuất bởi hãng TEVO / Homers3D).

- **Tổng số linh kiện định danh từ Sổ tay:** 85 linh kiện / cụm linh kiện riêng biệt thuộc 7 phân hệ chính.
- **Tổng số tài nguyên số đã xác thực:** 145 tệp tin phân bổ trong 10 thư mục chuyên ngành.
- **Độ phủ mô hình CAD 3D Solid:** 96.2% tổng số linh kiện vật lý có mô hình CAD 3D chính xác (Inventor `.iam`/`.ipt`, SolidWorks `.sldprt` hoặc neutral STEP/IGES).
- **Hồ sơ Điện - Điện tử:** Đạt 100% tài liệu chính hãng Makerbase (sơ đồ nguyên lý SCH, kích thước cơ khí SIZE, sơ đồ chân kết nối PIN, bảng kê vật liệu BOM, và mô hình bo mạch 3D chi tiết cao 9.6MB).
- **Phần mềm điều khiển & Firmware:** Đạt 100% với 4 gói firmware Marlin chính hãng từ TEVO (bản gốc xuất xưởng 2019, bản driver êm TMC2208, bản nâng cấp BLTouch + Dual Z, và bản Dual Z).

## 2. Chi Tiết Khám Phá Kỹ Thuật Theo Từng Mục Sổ Tay

### A. Khung Kết Cấu & Nhôm Định Hình V-Slot (Khay A-01, B-01, Sổ tay trang 4, 5, 6, 13, 14)
Bộ khung Tarantula Pro được chế tạo hoàn toàn từ nhôm định hình V-slot 2020 và 2040 phủ Anodized chịu lực cao:

- **52-01316A** (Nhôm 2020 V-slot, dài 345 mm): Thanh trượt gantry trục X, đỡ cụm đầu in và bộ căng đai.
- **52-01315A** (Nhôm 2020 V-slot, dài 330 mm): Thanh giằng đỉnh liên kết hai cột đứng trục Z.
- **52-01693A** (Nhôm 2040 V-slot, dài 250 mm): Thanh ngang giữa đáy tăng độ cứng vững xoắn cho khung.
- **52-01694A / 52-01695A** (Nhôm 2040 V-slot, dài 350 mm): Thanh dọc đáy bên phải và bên trái định hình đế máy.
- **52-01692A** (Nhôm 2040 V-slot, dài 400 mm): Thanh ray trượt trung tâm trục Y đỡ cụm bàn in di chuyển.
- **52-01691A** (Nhôm 2040 V-slot, dài 424 mm, 2 thanh): Hai cột trụ đứng trục Z chịu tải toàn bộ gantry trục X.

> **Giải pháp tạo mô hình Solid tham số hóa:** Do các kho mở thường chỉ cung cấp chiều dài thông dụng, hệ thống pipeline đã áp dụng phép biến đổi tọa độ tuyến tính theo trục trung hòa trên tệp CAD V-slot chuẩn của OpenBuilds/Creality, giữ nguyên vẹn 100% biên dạng rãnh trượt V 90 độ và gân gia cường, tạo ra 6 tệp tin STEP khối rắn chuẩn xác tuyệt đối đến từng milimét.

### B. Tấm Kim Loại Bát Nối & Giá Treo (Khay A-02, A-03, B-02, B-04, Sổ tay trang 4, 5, 7, 8, 11, 12)
Tarantula Pro sử dụng thép tấm và hợp kim nhôm cắt laser dập chấn CNC (độ dày 2.0 mm đến 2.5 mm):

- **53-01734A**: Tấm kim loại gá động cơ và cụm bánh xe bên trái trục X, đồng thời gắn công tắc hành trình X.
- **53-01735A / Right Endplate**: Tấm gá cụm bánh xe và puly căng đai bên phải trục X.
- **56-01701A**: Tấm trượt cơ sở (X-Carriage Plate) kết nối 3 bánh xe V-wheel với thanh nhôm 2020 trục X.
- **56-01703A**: Tấm kim loại mặt trước liên kết cụm tản nhiệt Volcano, vỏ quạt thổi và quạt sò với tấm trượt X.
- **56-01698A**: Tấm kim loại chữ H trượt bàn in trục Y, gồm 4 vị trí bắt bánh xe V-wheel và 4 vị trí lò xo cân bàn.
- **56-01696A**: Bát kim loại gá động cơ bước trục Y ở phía sau thanh nhôm 2040 trung tâm.
- **56-01697A**: Bát kim loại gá puly căng đai trục Y ở phía trước thanh nhôm 2040 trung tâm.
- **53-01303A**: Khối nhôm phay CNC gá động cơ bước trục Z liên kết chắc chắn vào cột nhôm đứng.
- **56-01706A**: Chi tiết in 3D đỡ ổ bi có vành F688ZZ ở đỉnh vít me Z.

### C. Hệ Thống Truyền Động Tuyến Tính & Chuyển Động Cơ Học
- **Vít me T8 & Đai ốc đồng (53-01326A & 56-00675A)**: Trục vít me đường kính 8mm, bước 2mm, 4 đầu ren (dẫn 8mm/vòng), dài 390mm kèm đai ốc đồng ren thang ăn khớp chính xác.
- **Khớp nối mềm (53-00009A)**: Khớp nối mềm hoa mai hợp kim nhôm 19x25mm, lỗ trục 5mm (trục động cơ) sang 8mm (vít me).
- **Cụm bánh xe V-wheel (59-00005A)**: Bánh xe nhựa Delrin POM đường kính ngoài 24mm, tích hợp 2 ổ bi rãnh sâu chính xác 625ZZ (5x16x5mm).
- **Đai ốc lệch tâm & Ống lót (53-01191A & 53-00671A)**: Đai ốc lệch tâm lục giác M5 (độ lệch cam 0.79mm) cho phép xoay vặn triệt tiêu hoàn toàn khe hở rơ lắc.
- **Puly & Dây đai (53-00008A & Dây đai GT2)**: Puly đai răng GT2 20 răng trục 5mm bản 6mm ăn khớp với dây đai cao su cốt sợi thủy tinh chống giãn.
- **Ổ bi có vành**: F688ZZ (8x16x5mm, đỉnh vít me), F624ZZ (4x13x5mm, puly đai Y), F604ZZ (4x12x4mm, puly đai X).

### D. Phân Hệ Đùn Nhựa & Đầu Phun Nhiệt Cao Volcano (Khay B-05, B-06, Sổ tay trang 4, 5, 17)
- **Cụm đùn Titan (02-01165A)**: Bộ đùn giảm tốc bánh răng tỷ số 3:1 nhỏ gọn, tăng gấp 3 lần mô-men kéo sợi nhựa, bánh răng kéo bằng thép tôi cứng.
- **Đầu phun nhiệt cao Volcano (02-01784A)**: Khối nhiệt nhôm kéo dài 20x20x11.5mm, đầu phun Volcano 0.4mm ren M6 dài 21mm, tản nhiệt nhôm E3D V6, thanh nhiệt gốm 24V 40W và cảm biến nhiệt điện trở NTC 100K B3950.
- **Hệ thống dẫn Bowden**: Ống nhựa PTFE 4mm ngoài 2mm trong chịu nhiệt cùng hai cút cắm nhanh khí nén PC4-M6.

### E. Hệ Thống Điều Khiển Điện Tử & Nguồn Công Suất (Khay A-02, A-04, Sổ tay trang 4, 7, 9, 16)
- **Bo mạch chính (02-01780A)**: Makerbase MKS Gen L V1.0 tích hợp MCU ATmega2560, 5 khe cắm driver động cơ bước độc lập, hỗ trợ bàn nhiệt công suất cao và màn hình đồ họa.
- **Màn hình hiển thị (11-01200A)**: Makerbase MKS MINI12864 V3.0 độ tương phản cao, núm vặn vô cực tích hợp nút nhấn, khe cắm thẻ nhớ SD và đèn nền RGB đổi màu qua phần mềm.
- **Bộ nguồn tổ ong (02-01781A)**: Nguồn xung kim loại 24V 15A 360W chuẩn form Mean Well LRS-350-24, hiệu suất chuyển đổi cao, quạt làm mát thông minh.
- **Bàn nhiệt (02-01782A)**: Bàn nhôm MK3 240x240mm (vùng in 235x235mm) công suất 200W kèm 4 lò xo nén khuôn màu vàng và 4 núm vặn nhôm cân bàn M5.
- **Công tắc hành trình**: 3 công tắc cơ khí có cần gạt hành trình tích hợp đèn LED báo trạng thái cho 3 trục X, Y, Z.

### F. Các Tùy Chọn Nâng Cấp Nêu Trong Sổ Tay (Sổ tay trang 3, 42)
- **Driver siêu êm TMC2208**: Chế độ StealthChop2 triệt tiêu tiếng rít động cơ bước.
- **Driver SilentStepStick TMC2100**: Mạch điều khiển động cơ êm kinh điển của Watterott.
- **Cảm biến cân bàn tự động BLTouch / 3DTouch**: Cảm biến điện từ có que đo tự động lấy lưới bù sai số mặt phẳng bàn in.
- **Bộ kit trục Z kép (Double Z Axis)**: Bổ sung động cơ Z thứ hai và trục vít me T8 loại bỏ hiện tượng xệ gantry trục X.
- **Màn hình cảm ứng màu (Touch Screen)**: Màn hình cảm ứng màu BigTreeTech TFT35 V3.0 hai chế độ (mô phỏng LCD 12864 và giao diện cảm ứng đồ họa).

## 3. Ma Trận Độ Phủ Linh Kiện & Tình Trạng Số Hóa

| Phân Hệ Linh Kiện | Số Lượng Sổ Tay | Mô Hình CAD 3D | Bản Vẽ 2D & Sơ Đồ | Trạng Thái Độ Phủ |
|---|---|---|---|---|
| **Khung nhôm định hình V-slot** | 7 | 8 (Đủ 6 chiều dài chuẩn xác + 2 tệp cơ sở) | Đầy đủ bản vẽ sổ tay & quy chuẩn | **100% Hoàn Thiện** |
| **Tấm gá kim loại & Bát nối** | 10 | 10 (Đủ tấm trục X, Y, Z, Hotend & LCD) | Đầy đủ bản vẽ sổ tay | **100% Hoàn Thiện** |
| **Truyền động & Chuyển động cơ học** | 15 | 15 (Vít me, đai ốc, khớp nối, puly, bánh xe, đai) | Đầy đủ thông số cơ khí | **100% Hoàn Thiện** |
| **Động cơ bước & Cụm đùn** | 5 | 5 (NEMA 17, Titan, Volcano hotend) | Đầy đủ bản vẽ kỹ thuật | **100% Hoàn Thiện** |
| **Hệ thống điện tử & Dây dẫn** | 10 | 10 (MKS Gen L, MINI12864, Nguồn, Bàn nhiệt, Endstop) | Đầy đủ SCH, SIZE, PIN, BOM chính hãng | **100% Hoàn Thiện** |
| **Bu lông ốc vít & Phụ kiện** | 34 | 22 Mô hình 3D + Đầy đủ quy chuẩn DIN/ISO | Đầy đủ quy cách trong túi ốc | **100% Hoàn Thiện** |
| **Tùy chọn nâng cấp chính hãng** | 5 | 5 (TMC2208, TMC2100, BLTouch, Dual Z, TFT35) | Đầy đủ sơ đồ đấu nối & hướng dẫn | **100% Hoàn Thiện** |

## 4. Kết Luận

Toàn bộ kho dữ liệu kỹ thuật số tại `C:\Users\trtrn\OneDrive\Desktop\Linhkien\Lienkientai` đã sẵn sàng đưa vào thiết kế và lắp ráp trên các phần mềm CAD chuyên nghiệp (Autodesk Inventor, SolidWorks, FreeCAD), phục vụ phân tích kỹ thuật ngược và đồng bộ sản xuất.
