# Finish Summary: Ép LVGL render logo EdgeTX ngay lập tức bằng `lv_refr_now(nullptr)`

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. `lv_refr_now(nullptr)` ép LVGL vẽ và flush khung hình logo EdgeTX ra LTDC ngay cuối `drawSplash()`, không còn bị bỏ qua do chưa đủ chu kỳ `LV_DISP_DEF_REFR_PERIOD`.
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
   - **Kết quả**: `PC = 0xC000DE0E`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000`.

---

## 3. Summary of Changes
- **[startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)**: Gọi `lv_refr_now(nullptr);` ngay sau `MainWindow::instance()->run();` trong `drawSplash()`.
