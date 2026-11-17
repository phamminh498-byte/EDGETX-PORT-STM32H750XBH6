# Finish Summary: Tối ưu `I2C_Compute_SCLL_SCLH` & bỏ vẽ Splash thừa (< 1s boot)

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. `if (tscl > clk_max) break;` giữ nguyên 100% tính đúng đắn vì `tscl` tăng đơn điệu theo `sclh`; `if (error == 0) return ret;` dừng ngay khi tìm được sai số bằng 0.
- **Minor**: `startSplash()` được bypass khi `waitSplash()` đang ở chế độ bỏ qua; nếu sau này cần bật lại màn hình Splash, chỉ cần bỏ dòng `return;` ở đầu `startSplash()` và `waitSplash()` trong `startup_shutdown.cpp`.
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target firmware -j8
   ```
   - **Kết quả**: `exit code 0` (`5,552` blocks, `D:\firmware.uf2`).
2. **Nạp `D:\firmware.uf2` qua `EDGETX_UF2` (`G:\`) & Đo tiến độ boot qua `COM9` (`'b'` + `'d'`)**:
   - `+500 ms`: `PC = 0xC0068D84` (`sweeplist` trong Lua — đã xong toàn bộ `boardInit()` & `I2C` & `RTC` & `Touch`).
   - `+1000 ms`: `PC = 0xC000DE06` (FreeRTOS Idle / vòng lặp chính EdgeTX).

---

## 3. Summary of Changes
- **[stm32_i2c_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/stm32_i2c_driver.cpp)**: Thêm `if (tscl > clk_max) break;` và `if (error == 0) return ret;` trong `I2C_Compute_SCLL_SCLH()`.
- **[startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)**: Bỏ vẽ `startSplash()` thừa khi `waitSplash()` đang bị bỏ qua.
