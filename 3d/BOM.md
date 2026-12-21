# BOM - Hộp DeskDECK (Waveshare ESP32-S3 Touch LCD 4")

Thiết kế: `3d/Waveshare_4InchLCD_Box.FCStd` (khối lập phương 84.2 mm, LCD tràn viền,
nắp sau nam châm, khay pin trên ClampPlate).

## 1. Chi tiết in 3D

| # | Chi tiết (object trong FreeCAD) | SL | Ghi chú |
|---|---|---|---|
| 1 | `Block` - thân hộp | 1 | Vách 2.5 mm, chữ khoét xuyên. Kính LCD nằm phẳng với mặt trước. |
| 2 | `BackDoor` - nắp sau | 1 | Dày 3 mm, mép vát 45°. Có gờ định vị và 4 mấu giữ nam châm ở mặt trong. |
| 3 | `ClampPlate` - tấm kẹp board + khay pin | 1 | Bắt vít vào 4 trụ M2.5 phía sau board. Khay pin in liền. |
| 4 | `SideCover` - nắp che hốc cạnh phải | 1 | Dày 1 mm, có chữ khắc sâu 0.6 mm. Gờ cắm 1.4 mm định vị, 2 nam châm 3 × 2 mm giữ nắp. Che USB-C, khe thẻ nhớ và 3 nút. Gỡ ra khi sạc. |

`Battery_ref` và `Magnets_3x2_ref` chỉ là mẫu để canh vị trí, **không in**.

## 2. Pin

| Thông số | Giá trị |
|---|---|
| Loại | LiPo 1S **3.7 V**, có mạch bảo vệ (PCM) |
| Dung lượng | **4000 mAh** |
| Kích thước | **12 × 40 × 65 mm** (dày × rộng × dài) |
| Đầu ra | Dây trần đỏ (+) / đen (−) |
| Nơi mua (lúc thiết kế) | Shopee, shop "SHOP PIN UY TÍN", tin "Pin sạc Lipo 3.7V Dung Lượng Từ 50-10000mAh có mạch bảo vệ", chọn mã **4000mah 12x40x65MM** (khoảng 103.000đ sau voucher, giá ngày 21/12/2026) |
| Thời gian dùng ước tính | Khoảng 6–12 giờ khi màn sáng (ước lượng, phụ thuộc độ sáng và Wi-Fi) |

Kích thước tối đa khay nhận được: **12 × 40 × 65 mm**. Pin thay thế phải dày không quá
12 mm, rộng không quá 40 mm, dài không quá 65 mm. Pin dài 90 mm (ví dụ 903090) **không vừa hộp**.

Lưu ý:
- Board nhận pin qua đầu **PH2.0 2 chân**. Pin ra dây trần nên phải hàn hoặc bấm thêm đầu PH2.0.
- **Kiểm tra cực** đỏ (+) và đen (−) với ký hiệu +/− cạnh cổng BAT trên board trước khi cắm. Cắm ngược cực có thể hỏng mạch sạc.
- Nhìn đầu pin phải có tấm mạch bảo vệ nhỏ (thường dán băng vàng).

## 3. Linh kiện mua thêm

| # | Linh kiện | SL | Quy cách | Dùng để |
|---|---|---|---|---|
| 1 | Vít M2.5 × 8 | 4 | Đầu tròn lục giác chìm (ISO 7380), đầu Ø4.4 × 1.5 mm | Bắt ClampPlate vào trụ M2.5 trên board |
| 2 | Nam châm đất hiếm tròn 6 × 3 mm | 4 | N35–N52 | Gắn vào 4 trụ trong thân hộp |
| 3 | Nam châm đất hiếm tròn 6 × 1.5 mm | 4 | N35–N52 | Gắn vào 4 mấu ở mặt trong nắp sau |
| 4 | Dây dán gai (velcro) bản 12 mm | 2 | Mỗi sợi khoảng 15 cm | Ôm pin vào khay qua 2 khe |
| 5 | Dây đầu PH2.0 2 chân (cái) | 1 | Dài khoảng 8–10 cm | Nối pin vào cổng BAT của board |
| 6 | Keo 502 (CA) | 1 | | Dán nam châm vào hốc |
| 7 | Băng keo 2 mặt VHB mỏng (tùy chọn) | 1 | Bản 2–3 mm | Dán dưới viền kính LCD cho êm và không kêu |
| 8 | Pin RTC sạc được (tùy chọn) | 1 | Đầu 1.0 mm 2 chân | Giữ giờ khi rút nguồn |
| 9 | Nam châm đất hiếm tròn 3 × 2 mm | 4 | N35–N52 | 2 cái trong hốc cạnh phải của thân hộp, 2 cái ở mặt sau SideCover |

## 4. Lắp ráp

1. Ép nam châm vào hốc và nhỏ keo 502. Lắp từng cặp (thân - nắp) và thử cho **hút nhau** trước khi keo khô để không dán ngược cực.
2. Đặt board vào từ **mặt trước**. Kính tì lên mép trước 4 vách.
3. Hàn dây PH2.0 vào pin. Bỏ pin vào khay, luồn 2 dây velcro qua khe và ôm chặt pin.
4. Cắm dây pin vào cổng PH2.0. Dây đi qua khe ở cạnh trên của khay và khuyết trên ClampPlate.
5. Thả ClampPlate cùng pin vào từ **phía sau**, vặn 4 vít M2.5.
6. Đậy nắp sau (nam châm tự hút). Mở nắp bằng rãnh nhỏ ở giữa mép dưới.
7. Nam châm `SideCover`: thả 2 nam châm 3 × 2 mm qua 2 lỗ nhỏ ở đầu trên và đầu dưới hốc cạnh phải, cho vào tận đáy cốc, nhỏ keo 502. Gắn 2 nam châm còn lại vào 2 hốc ở mặt sau nắp (nam châm lòi ra khoảng 1.4 mm). Thử cho hút nhau trước khi keo khô.
8. Ấn `SideCover` vào hốc cạnh phải. Khi cần sạc pin hoặc bấm nút: cạy nhẹ ở rãnh nhỏ cạnh dưới để gỡ nắp.
