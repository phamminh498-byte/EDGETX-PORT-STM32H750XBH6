# Finish Summary: Tối ưu tốc độ khởi động EdgeTX (< 1.5s như TX15)

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có. (Đã giữ lại `ExtFLASH_Init()` trong `boardBLPreJump()` để tránh lỗi BusFault `0x90000000` khi bỏ qua `boardBLStartCondition()` qua `_reboot_cmd == 0xCAFEDEAD`).
- **Major**: Không có.
- **Minor**: Cảnh báo biên dịch cũ không liên quan trong `board.cpp:82` (`'void gyroInit()' defined but not used`).
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Bootloader & Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8
   ```
   - **Kết quả**: `exit code 0`.
2. **Nạp `D:\bootloader.bin` (`53,616` bytes) & `D:\firmware.uf2`**: **PASS**.
3. **Kiểm tra thời gian khởi động qua `COM9` (`'b'` -> `1.5s` -> `'d'`)**:
   - **Kết quả**: `PC = 0xC000915E`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` (EdgeTX đã chạy ổn định trong SDRAM chỉ sau ~1.5 giây).

---

## 3. Summary of Changes
- **[CMakeLists.txt](file:///D:/edgetx/radio/src/targets/fk750m5/CMakeLists.txt)**: Thêm `-DLSE_STARTUP_TIMEOUT=200U`.
- **[rtc_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/rtc_driver.cpp)**: Thêm fallback sang `RCC_LSI_ON` / `RCC_RTCCLKSOURCE_LSI` nếu `LSE` không khởi động trong `200ms`.
- **[board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp)**: Giữ nguyên `ExtFLASH_Init()` trong `boardBLPreJump()`.
