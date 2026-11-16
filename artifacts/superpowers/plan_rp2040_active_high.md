# Kế hoạch Triển khai: Firmware RP2040 - Cơ Chế Kích Dương (Active HIGH)

Mục tiêu:
Cập nhật firmware `D:\rp2040_i2c_emulator\src\main.cpp` sang chế độ Kích Dương (Active HIGH) cho nút nguồn GP1 và chân điều khiển MOSFET GP0.

## 1. Các điểm thay đổi trong mã nguồn:
1. **Chân GP1 (`PIN_BTN_READ`)**:
   - Cấu hình sang `INPUT_PULLDOWN` (hoặc `INPUT` khi đã có trở phân áp ngoài kéo GND).
   - Logic nhận diện bấm nút: `isPressed = (digitalRead(PIN_BTN_READ) == HIGH);`
2. **Chân GP0 (`PIN_MOSFET_HOLD`)**:
   - Khi chạy: xuất `HIGH (3.3V)` để giữ mở MOSFET.
   - Khi tắt máy: xuất `LOW (0V)` để ngắt MOSFET.
3. **Chân GP29 (`PIN_TO_EDGETX_KEY`)**:
   - Khi người dùng giữ nút quá 2 giây: xuất `HIGH` sang chân `PA4` của STM32H750 để kích hoạt tắt máy an toàn.
4. **Giữ nguyên các chức năng cốt lõi**:
   - Quét phím PCA9555 x2 (`0x74`, `0x75`).
   - Điều khiển âm lượng TAS2505 / MAX98357A (`0x18`).
   - Core 1 chạy On-board SWD Debugger (`GP23=CLK`, `GP24=DIO`) kiểm tra STM32H750.

## 2. Các bước thực hiện:
- Cập nhật file `D:\rp2040_i2c_emulator\src\main.cpp`.
- Biên dịch bằng `pio.exe`.
- Xuất file `.uf2` ra `D:\rp2040_edgetx_emulator.uf2`.
- Kiểm tra dung lượng và ngày giờ file.
