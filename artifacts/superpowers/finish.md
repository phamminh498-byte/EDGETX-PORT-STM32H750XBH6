# Finish Summary: Sửa lỗi trắng màn hình khi khởi động EdgeTX & Ổn định SWD RP2040

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. Đã kiểm tra giữ đèn nền tắt (`gpio_clear`) trong `backlightLowInit()`, chỉ bật đèn nền ở `boardBLInit()` (khi vào UF2 Bootloader) hoặc tại `BACKLIGHT_ENABLE()` sau `startSplash()` của EdgeTX Firmware.
- **Minor**: Cảnh báo biên dịch cũ không liên quan trong `board.cpp:82` (`'void gyroInit()' defined but not used`).
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Bootloader & Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8
   ```
   - **Kết quả**: `exit code 0` (`D:\bootloader.bin`: `53,640` bytes, `D:\firmware.uf2`: `2,873,856` bytes).
2. **Nạp RP2040 SWD ổn định (`delayMicroseconds(1)`) & Nạp `D:\bootloader.bin` qua `COM9` (`'f'`)**:
   - **Kết quả**: `[SWD-FLASH] SUCCESS! Bootloader flashed & verified. Resetting into UF2 Bootloader...`
3. **Nạp `D:\firmware.uf2` qua `G:\` (`EDGETX_UF2`) & Kiểm tra trạng thái CPU (`COM9` `'d'`)**:
   - **Kết quả**: `PC = 0xC000DE2C`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` (EdgeTX đang chạy ổn định trong SDRAM).

---

## 3. Summary of Changes
- **[backlight_driver.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/backlight_driver.cpp)**: `backlightLowInit()` giữ `BACKLIGHT_GPIO` mức LOW (`gpio_clear`).
- **[board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp)**: Thêm `backlightInit()` vào `boardBLInit()`.
- **[swd_dap.h](file:///D:/rp2040_i2c_emulator/src/swd_dap.h)**: Tăng `clock_delay()` lên `delayMicroseconds(1)` và thêm log `SR1`/`CR1` khi timeout xóa sector.
