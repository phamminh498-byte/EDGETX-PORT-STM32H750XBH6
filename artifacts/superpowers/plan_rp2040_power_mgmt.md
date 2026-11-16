# Kế hoạch Triển khai: Quản lý nguồn thông minh (Power Management) trên RP2040

Firmware RP2040 hiện tại (`D:\rp2040_i2c_emulator\src\main.cpp`) đang giả lập:
1. Chip PCA9555 (0x74: SW1..SW6)
2. Chip PCA9555 (0x75: SA..SF & Trims)
3. Chip TAS2505 (0x18: Volume/Gain điều khiển MAX98357A)

Chúng ta sẽ bổ sung module **Power Management** theo đúng luồng người dùng yêu cầu:
- **GP0 (`PIN_MOSFET_HOLD`)**: Ngay khi setup() chạy, kéo HIGH để chốt giữ MOSFET mở nguồn.
- **GP1 (`PIN_BTN_READ`)**: Đọc nút nguồn ngoài vỏ (khi người dùng bấm đè 2 giây).
- **GP29 (`PIN_TO_EDGETX_KEY`)**: Kéo HIGH báo cho STM32H750 (EdgeTX) đếm ngược tắt máy và lưu SD.
- **Lắng nghe EdgeTX shutdown**: Khi EdgeTX kéo PWR_ON về LOW (hoặc qua timeout an toàn), RP2040 hạ `PIN_MOSFET_HOLD = LOW` ngắt sạch điện.

## Các bước thực hiện:
1. Thêm định nghĩa các chân Power vào `D:\rp2040_i2c_emulator\src\main.cpp`.
2. Khởi tạo `setup_power()` kích mở `PIN_MOSFET_HOLD` ngay dòng đầu tiên của `setup()`.
3. Viết hàm `handle_power_state()` chạy trong `loop()` với bộ lọc chống rung (debounce), đếm giữ nút 2 giây không chặn (non-blocking) để không làm đơ bus I2C.
4. Biên dịch và kiểm tra bằng PlatformIO CLI (`pio run -d D:\rp2040_i2c_emulator`).
