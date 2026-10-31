# TỔNG QUAN DỰ ÁN SỐ HÓA BẢN SAO SỐ — MÁY IN 3D TEVO TARANTULA PRO

## Giới Thiệu Dự Án

Thư mục này chứa toàn bộ bản sao số (Digital Twin), tài nguyên kỹ thuật, mô hình CAD 3D, sơ đồ mạch và phần mềm nhúng được bóc tách và thu thập hoàn chỉnh cho dòng máy in 3D **TEVO Tarantula Pro** (hãng sản xuất TEVO / Homers3D), dựa trên tài liệu lắp ráp chính hãng `TarantulaPro_AssemblyManual_601(1).pdf`.

### Sơ Đồ Cây Thư Mục Dự Án

```text
Lienkientai/
├── 00_Tai_Lieu_Tong_Quan/         # Sổ tay danh mục, sổ đăng ký nguồn gốc, báo cáo tổng quan
│   ├── danh_muc_linh_kien.csv     # Bảng danh mục 85 linh kiện định dạng CSV
│   ├── danh_muc_linh_kien.md      # Bảng tra cứu danh mục định dạng Markdown
│   ├── so_dang_ky_nguon_goc.csv   # Đăng ký xuất xứ, URL, bản quyền từng tệp tin CSV
│   ├── tong_quan_du_an.md         # Báo cáo tổng quan dự án kỹ thuật số
│   └── tom_tat_thu_thap.md        # Bản tóm lược điều hành kết quả thu thập
├── 01_So_Tay_Huong_Dan_Goc/       # Sổ tay lắp ráp gốc của nhà sản xuất (46 trang)
├── 02_Cum_Lap_Rap_Hoan_Chinh/     # Các cụm lắp ráp hoàn chỉnh
│   ├── CAD_Goc_Inventor/          # Cụm lắp ráp Inventor (.iam) & các chi tiết (.ipt)
│   │   └── Cac_Chi_Tiet_Roi/      # Toàn bộ chi tiết thành phần (.ipt)
│   ├── Mo_Hinh_Luoi_3D/           # Mô hình dạng lưới STL/OBJ
│   └── Dinh_Dang_Trung_Gian_STEP/ # Mô hình lắp ráp trung gian định dạng STEP AP214
├── 03_Linh_Kien_Co_Khi/           # Từng linh kiện cơ khí riêng biệt
│   ├── Nhom_Dinh_Hinh_Khung/      # Nhôm định hình V-slot 2020 & 2040 chuẩn 6 chiều dài
│   ├── Tam_Ga_Va_Ke_Goc/          # Các tấm kim loại cắt laser gá động cơ và con lăn
│   ├── Vit_Me_Va_Khop_Noi/        # Vít me T8 390mm, đai ốc đồng, khớp nối mềm 5-8mm
│   ├── Vong_Bi_Va_Banh_Xe_V/      # Bánh xe V-wheel 24mm, ổ bi F688ZZ, F624ZZ, F604ZZ
│   ├── Day_Dai_Va_Puly/           # Puly răng GT2 20T trục 5mm, dây đai cao su GT2 bản 6mm
│   ├── Dong_Co_Buoc/              # Động cơ bước NEMA 17 thân 40mm 1.5A
│   ├── Bo_Dun_Va_Dau_In/          # Cụm hotend Volcano: khối nhiệt, đầu phun, tản nhiệt, ống PTFE
│   ├── Bu_Long_Oc_Vit_Phu_Kien/   # Toàn bộ bu lông, ốc vít, đai ốc T-nut, lò xo bàn in
│   └── Chi_Tiet_In_3D/            # Chi tiết in 3D đỡ ổ bi vít me Z
├── 04_Linh_Kien_Dien_Tu/          # Hệ thống điện tử và điều khiển
│   ├── Bo_Mach_Chinh/             # Bo mạch Makerbase MKS Gen L V1.0 (CAD 9.6MB, SCH, PIN, BOM)
│   ├── Man_Hinh_Hien_Thi/         # Màn hình MKS MINI12864 V3.0 (SCH, DXF 2D, STL vỏ, Pinout)
│   ├── Nguon_Dien/                # Nguồn tổ ong 24V 15A 360W và Datasheet Mean Well LRS-350
│   ├── Cam_Bien_Hanh_Trinh/       # Công tắc hành trình cơ khí có cần gạt
│   ├── Ban_Nhiet/                 # Bàn nhiệt nhôm MK3 240x240mm 24V
│   └── Day_Cap_Va_Dau_Noi/        # Sơ đồ đấu nối dây cáp và sơ đồ chân
├── 05_Bang_Thong_So_Va_Ban_Ve/    # Sổ tay hướng dẫn người dùng cộng đồng và bản vẽ kỹ thuật
├── 06_Phan_Mem_Nhung_Firmware/    # 4 gói mã nguồn Firmware Marlin chính hãng từ TEVO
├── 07_Linh_Kien_Nang_Cap/         # Driver TMC2208, TMC2100, BLTouch, màn hình cảm ứng BTT TFT35 3D
├── 08_Bao_Cao_Ky_Thuat/           # Báo cáo kỹ thuật khám phá, nguồn gốc và kiểm định
│   ├── BAO_CAO_KHAM_PHA_LINH_KIEN.md # Báo cáo kỹ thuật chi tiết đối chiếu sổ tay
│   ├── NGUON_GOC_CAD.md           # Sổ đăng ký nguồn gốc và bản quyền CAD
│   └── BAO_CAO_KIEM_DINH_TAI_VE.md # Báo cáo kiểm định toàn vẹn tệp tin
└── 09_Kiem_Dinh_Toan_Ven/         # Bảng mã băm mật mã SHA-256 toàn vẹn tệp tin
    └── bang_ma_bam_sha256.txt     # Bảng mã băm đối chiếu toàn bộ 145 tệp tin     # Bảng mã băm đối chiếu toàn bộ 145 tệp tin
```

### Liên Kết Nhanh Đến Các Báo Cáo

- **Danh mục linh kiện (CSV):** [`00_Tai_Lieu_Tong_Quan/danh_muc_linh_kien.csv`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/00_Tai_Lieu_Tong_Quan/danh_muc_linh_kien.csv)
- **Danh mục linh kiện (Markdown):** [`00_Tai_Lieu_Tong_Quan/danh_muc_linh_kien.md`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/00_Tai_Lieu_Tong_Quan/danh_muc_linh_kien.md)
- **Sổ đăng ký nguồn gốc (CSV):** [`00_Tai_Lieu_Tong_Quan/so_dang_ky_nguon_goc.csv`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/00_Tai_Lieu_Tong_Quan/so_dang_ky_nguon_goc.csv)
- **Sổ đăng ký bản quyền CAD (Markdown):** [`08_Bao_Cao_Ky_Thuat/NGUON_GOC_CAD.md`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/08_Bao_Cao_Ky_Thuat/NGUON_GOC_CAD.md)
- **Báo cáo khám phá linh kiện:** [`08_Bao_Cao_Ky_Thuat/BAO_CAO_KHAM_PHA_LINH_KIEN.md`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/08_Bao_Cao_Ky_Thuat/BAO_CAO_KHAM_PHA_LINH_KIEN.md)
- **Báo cáo kiểm định toàn vẹn tệp tin:** [`08_Bao_Cao_Ky_Thuat/BAO_CAO_KIEM_DINH_TAI_VE.md`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/08_Bao_Cao_Ky_Thuat/BAO_CAO_KIEM_DINH_TAI_VE.md)
- **Bảng mã băm mật mã SHA-256:** [`09_Kiem_Dinh_Toan_Ven/bang_ma_bam_sha256.txt`](file:///C:/Users/trtrn/OneDrive/Desktop/Linhkien/Lienkientai/09_Kiem_Dinh_Toan_Ven/bang_ma_bam_sha256.txt)
