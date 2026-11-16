# Tổng kết phiên làm việc (2026-11-16) — EdgeTX FK750M5-XBH6 + RP2040

## 1. Trạng thái phần cứng & Firmware đã nạp
- **Board chính:** FanKe `FK750M5-XBH6-V1.1` (STM32H750XBH6, 8MB QSPI Flash `0x90000000`, 32MB SDRAM `0xC0000000`, LCD RGB 480x272 ST7282, Cảm ứng điện dung GT911 trên `PG3`/`PG7`).
- **Bootloader:** `D:\bootloader.bin` (`53,640` bytes) đã nạp qua SWD vào `0x08000000`.
- **Firmware:** `D:\firmware.uf2` (`2,873,856` bytes) đã nạp qua `EDGETX_UF2` (`G:\`) vào QSPI Flash `0x90000000`.
- **RP2040 Emulator (`COM9`):** `D:\rp2040_i2c_emulator` (đã đồng bộ vào `D:\edgetx\rp2040_i2c_emulator`).

---

## 2. Các vấn đề đã xử lý và xác nhận thành công trong phiên

1. **Tích hợp 7 phím điều hướng EdgeTX trên RP2040 (`COM9`) & sửa xung đột chân:**
   - Sửa [rp2040_i2c_emulator/src/main.cpp](rp2040_i2c_emulator/src/main.cpp): bỏ khai báo trùng `PIN_TRIM_T1U` (`GP22`) và `PIN_TRIM_T1D` (`GP26`) với `MAX_GAIN_PIN` / `MAX_SD_PIN`.
   - Bổ sung gửi phím ảo qua SWD (`0x24000128`) từ Serial `COM9`:
     - `'1'` `KEY_SYS`, `'2'` `KEY_MODEL`, `'3'` `KEY_TELE`, `'4'` `KEY_PAGEUP`, `'5'` `KEY_PAGEDN`, `'6'`/`'k'` `KEY_ENTER`, `'7'`/`'x'` `KEY_EXIT`.
2. **Ổn định giao tiếp SWD trên RP2040:**
   - Sửa [rp2040_i2c_emulator/src/swd_dap.h](rp2040_i2c_emulator/src/swd_dap.h): đặt `clock_delay()` = `delayMicroseconds(1)` (~400–500 kHz), giúp nạp `bootloader.bin` và debug qua dây jumper ổn định.
3. **Khắc phục màn hình sáng trắng lúc khởi động & tối ưu tốc độ boot:**
   - Sửa [backlight_driver.cpp](radio/src/boards/fk750m5/backlight_driver.cpp): `backlightLowInit()` giữ đèn nền TẮT (`gpio_clear`) khi mới cấp nguồn/Reset; bật đèn nền trong `boardBLInit()` ([board.cpp](radio/src/boards/fk750m5/board.cpp)) nếu vào Bootloader, hoặc tại `BACKLIGHT_ENABLE()` sau `startSplash()` của EdgeTX.
   - Sửa [tasks.cpp](radio/src/tasks.cpp) và [usb_driver.cpp](radio/src/targets/common/arm/stm32/usb_driver.cpp): bỏ vòng lặp nháy LED trễ `600ms` và vòng lặp busy-wait trong `usbStart()`.
4. **Thoát chế độ USB Storage chủ động:**
   - Sửa [main.cpp](radio/src/main.cpp): tại màn hình `USB Connected` (`UsbSDConnected`), cho phép chạm màn hình hoặc bấm `EXIT` để ngắt USB (`usbStop()`) và quay lại giao diện chính (`edgeTxResume()`).
5. **Sửa lỗi chấm than vàng trên Windows ở chế độ USB Serial (`VID_0483&PID_5740`):**
   - Sửa [usbd_desc.c](radio/src/targets/common/arm/stm32/usbd_desc.c): đặt `bDeviceClass = 0x02`, `bDeviceSubClass = 0x02` khi `USB_SERIAL_MODE`.
   - Đã kiểm tra trên Windows: **`USB Serial Device (COM11)` (`Status: OK`)**.
6. **Tài liệu & Đồng bộ GitHub:**
   - Tạo sơ đồ đấu nối đầy đủ tại [WIRING_FK750M5.md](WIRING_FK750M5.md).
   - Đẩy toàn bộ mã nguồn EdgeTX + RP2040 + tài liệu lên **`https://github.com/phamminh498-byte/EDGETX-PORT.git`** (nhánh `main`).
