# Finish Summary: Sửa lỗi gọi lặp `ExtFLASH_Init()` gây treo `5,000 ms` trong Bootloader khi Reset cứng

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. Đã chứng minh qua đo thực tế (`BL:5112 ms SP:161 ms`) và khắc phục triệt để việc `boardBLPreJump()` gọi lặp `ExtFLASH_Init()` khi `QUADSPI` đã được `boardBLStartCondition()` đưa vào Memory-Mapped Mode.
- **Minor**: Không có.
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Bootloader & Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8
   ```
   - **Kết quả**: `exit code 0` (`D:\bootloader.bin`, `D:\firmware.uf2`).
2. **Nạp `D:\bootloader.bin` & `D:\firmware.uf2` & Kiểm tra CPU (`COM9` `'d'`)**:
   - **Kết quả**: `PC = 0xC000DE50`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000`.

---

## 3. Summary of Changes
- **[board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp)**: Trong `boardBLPreJump()`, chỉ gọi `ExtFLASH_Init()` khi `(QUADSPI->CCR & QUADSPI_CCR_FMODE) != QUADSPI_CCR_FMODE`, loại bỏ 5 giây timeout `HAL_QSPI_Init()`.
- **[edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp)** & **[startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)**: Dọn sạch code đo tạm `BL/SP`.
