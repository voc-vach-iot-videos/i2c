# Giao tiếp I2C: 3 ESP32 chung một bus

Code và sơ đồ của video **Giới thiệu giao thức I2C** trên kênh Vọc Vạch IoT.

▶ Xem video: https://www.youtube.com/watch?v=T5Q90H8TTZc

![Thumbnail](images/thumbnail.png)

## Code demo

Hai sketch Arduino cho ESP32 (Arduino core 3.x, thư viện Wire). Serial Monitor 115200, kết thúc dòng newline, lệnh không phân biệt hoa thường. Địa chỉ nhận dạng `0x10` hoặc thập phân, chỉ trong 0x08-0x77.

## Đấu nối (3 ESP32: A, B, C)

| Dây | Nối |
|---|---|
| SDA | GPIO21 của cả 3 con, chung một dây |
| SCL | GPIO22 của cả 3 con, chung một dây |
| GND | chung cả 3 con |
| Trở kéo lên | 2 điện trở 4.7 kΩ: SDA lên 3.3V, SCL lên 3.3V (chỉ cần một cặp cho cả bus) |

Trở kéo lên nội của ESP32 quá yếu, phải gắn trở ngoài.

![Sơ đồ nối dây](images/so-do-noi-day.png)

## Nạp sketch (mỗi con nạp đúng 1 lần)

| Con | Vai trò | Sketch |
|---|---|---|
| A | Controller | `i2c_controller` |
| B, C | Target | `i2c_target` (cùng một code) |

Địa chỉ của target mặc định 0x10 và được lưu vào NVS. Trên C gõ `ADDR 0x11`.

## Lệnh trên con A (`i2c_controller`)

| Lệnh | Việc làm |
|---|---|
| `I2C SCAN` | quét 0x08-0x77, in địa chỉ tìm thấy |
| `I2C SEND <addr> <text>` | gửi text, in mã `endTransmission` kèm giải thích |
| `I2C READ <addr> [n]` | `requestFrom` n byte (mặc định 1), in các byte nhận được |
| `HELP` | in danh sách lệnh |

## Lệnh trên con B, C (`i2c_target`)

| Lệnh | Việc làm |
|---|---|
| `ADDR` | in địa chỉ hiện tại |
| `ADDR <addr>` | đặt địa chỉ mới, lưu NVS, áp dụng ngay (không cần nạp lại) |
| `HELP` | in danh sách lệnh |

## Ví dụ phiên Serial

Con C:
```
Thiet bi dia chi 0x10 san sang. Go HELP de xem lenh.
> ADDR 0x11
Da doi dia chi thanh 0x11 (da luu)
[0x11] Nhan: xin chao
```

Con A:
```
> I2C SCAN
Tim thay thiet bi o 0x10
Tim thay thiet bi o 0x11
Xong: 2 thiet bi
> I2C SEND 0x10 xin chao
Gui toi 0x10 (9 byte) -> ma 0: OK (co thiet bi tra loi ACK)
> I2C SEND 0x12 xin chao
Gui toi 0x12 (9 byte) -> ma 2: NACK dia chi (khong ai tra loi)
> I2C READ 0x10
Doc tu 0x10 (1 byte): 0
> I2C READ 0x10
Doc tu 0x10 (1 byte): 1
```

Demo lỗi trùng địa chỉ: trên C gõ `ADDR 0x10` (trùng B), A gõ `I2C SEND 0x10 xin chao` thì cả B và C cùng in; gõ `ADDR 0x11` trên C để sửa.

## Mã lỗi `endTransmission`

0 = OK, 1 = dữ liệu quá dài, 2 = NACK địa chỉ (không ai trả lời), 3 = NACK dữ liệu, 4 = lỗi khác, 5 = timeout.

## Ghi chú Arduino Uno

Uno dùng SDA = A4, SCL = A5 (Uno là 5V, nối với ESP32 3.3V cần mạch chuyển mức).
