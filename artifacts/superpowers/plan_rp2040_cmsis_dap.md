# Kế hoạch Triển khai: Tích hợp On-board CMSIS-DAP Debugger vào Firmware RP2040

Mục tiêu:
Biến con RP2040 bên trong tay điều khiển thành **Bộ On-board Debugger (CMSIS-DAP)** cho STM32H750, song song với việc giả lập I2C phím/âm thanh và quản lý nguồn.

## 1. Phân bổ chân phần cứng trên RP2040:
- **GP0**: `PIN_MOSFET_HOLD` (Quản lý nguồn)
- **GP1**: `PIN_BTN_READ` (Đọc nút bấm ngoài vỏ)
- **GP4, GP5**: `I2C SDA / SCL` (Giao tiếp phím & âm lượng với STM32)
- **GP28**: `PIN_FROM_EDGETX_ON` (Tín hiệu tắt nguồn từ STM32)
- **GP29**: `PIN_TO_EDGETX_KEY` (Tín hiệu báo tắt sang STM32)
- **GP23**: **`SWCLK`** (Chân xung nhịp debug nối sang chân `PA14 / CLK` của FanKe STM32H750)
- **GP24**: **`SWDIO`** (Chân dữ liệu debug nối sang chân `PA13 / DIO` của FanKe STM32H750)

*(Hai chân GP23 và GP24 hoàn toàn còn trống và nằm cạnh nhau, rất tiện hàn câu dây).*

---

## 2. Kiến trúc 2 nhân (Dual-Core):
- **Core 0:** 
  - Chạy `loop()` quét phím I2C (PCA9555 x2, TAS2505).
  - Quản lý logic nút nguồn và MOSFET.
- **Core 1:**
  - Chạy thư viện **DAP / CMSIS-DAP** kết nối qua USB Endpoint (HID hoặc Vendor-specific).
  - Khi cắm cáp Type-C vào PC: PC nhận diện thiết bị **CMSIS-DAP Debugger** và **CDC Serial Port**.
  - Tương thích trực tiếp với OpenOCD, pyOCD, STM32CubeProgrammer, Keil MDK, VS Code Cortex-Debug.

---

## 3. Các bước thực hiện:
1. Thêm cấu hình USB Stack (Adafruit TinyUSB hoặc Pico-DAP library) vào `platformio.ini` của `D:\rp2040_i2c_emulator`.
2. Tạo module `swd_dap.cpp` / `swd_dap.h` triển khai tập lệnh CMSIS-DAP v1/v2 cho SWD pin GP23 / GP24.
3. Kích hoạt chạy trên Core 1 bằng `multicore_launch_core1()`.
4. Biên dịch bằng `pio.exe` và kiểm tra tạo file `D:\rp2040_edgetx_emulator.uf2`.
5. Hướng dẫn kết nối dây và lệnh kiểm tra OpenOCD / GDB.
