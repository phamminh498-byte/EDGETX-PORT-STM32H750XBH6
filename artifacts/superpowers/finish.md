# Finish Summary: Khôi phục logo khởi động EdgeTX & bật đèn nền ngay sau `startSplash()`

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. `BACKLIGHT_ENABLE()` được gọi ngay sau `startSplash()` giúp logo hiện lên sớm (~0.4s sau Reset) trong lúc `storageReadRadioSettings()` và `sdInit()` chạy phía sau.
- **Minor**: Không có.
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target firmware -j8
   ```
   - **Kết quả**: `exit code 0` (`5,618` blocks, `D:\firmware.uf2`).
2. **Nạp `D:\firmware.uf2` qua `EDGETX_UF2` (`G:\`) & Kiểm tra CPU (`COM9` `'d'`)**:
   - **Kết quả**: `PC = 0xC000DE50`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` (chạy ổn định trong SDRAM).

---

## 3. Summary of Changes
- **[startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)**: Khôi phục `startSplash()` và `waitSplash()` bình thường.
- **[edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp)**: Bật `BACKLIGHT_ENABLE()` ngay sau `startSplash()`.
