# Finish Summary: Sửa `currentBacklightBright = 0` để bật sáng logo ngay lập tức

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. Đã sửa từ `BACKLIGHT_LEVEL_MAX` (`100`, tức độ sáng = `0`) sang `0` (tức độ sáng tối đa `100`) ngay sau `startSplash()` trong `edgetx.cpp`.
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
   - **Kết quả**: `PC = 0xC000DE50`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000`.

---

## 3. Summary of Changes
- **[edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp)**: Đổi `currentBacklightBright = requiredBacklightBright = 0;` trước `BACKLIGHT_ENABLE()` ngay sau `startSplash()`.
