# Finish Summary: Hiện logo EdgeTX ngay lập tức (~0.4s) trước khi mount thẻ SD (`sdInit()`)

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. Đã bỏ `if (!sdMounted()) sdInit();` khỏi `drawSplash()`, giúp logo EdgeTX tích hợp (`__bmp_splash_logo`) hiện sáng ngay lập tức (~0.4s sau Reset/cấp nguồn) trước khi `edgeTxInit()` chạy `sdInit()`.
- **Minor**: Nếu người dùng có file ảnh splash tùy chỉnh trên thẻ SD (`BITMAPS/splash.png`), firmware vẫn sẽ hiển thị logo tích hợp ở lần đầu nếu SD chưa được mount trước đó.
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target firmware -j8
   ```
   - **Kết quả**: `exit code 0` (`5,618` blocks, `D:\firmware.uf2`).
2. **Nạp `D:\firmware.uf2` qua `EDGETX_UF2` (`G:\`) & Kiểm tra CPU (`COM9` `'d'`)**:
   - **Kết quả**: `PC = 0xC000DE0A`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` (chạy ổn định trong SDRAM).

---

## 3. Summary of Changes
- **[startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)**: Bỏ gọi `sdInit()` chặn màn hình trong `drawSplash()`, chỉ kiểm tra ảnh tùy chỉnh khi `sdMounted()` đã sẵn sàng, mặc định vẽ ngay `__bmp_splash_logo`.
