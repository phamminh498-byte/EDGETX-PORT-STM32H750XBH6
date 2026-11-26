# Plan — Hiệu ứng Zoom mở/đóng trang mượt kiểu iOS (Mục 1)

## Reference & Hardware Reality
- Video tham khảo cho thấy hiệu ứng đóng/mở app iOS 26 (Liquid Glass: bung ra khi mở, thu nhỏ lại khi đóng).
- Trên STM32H750 + LVGL 8.3 không có shader 3D/blur real-time như GPU iPhone, nên để đạt độ mượt cao nhất vẫn giữ hiệu ứng **Zoom bung ra / thu vào** nhưng tối ưu CPU:
  1. Bỏ `lv_obj_set_style_radius` (bo góc phần mềm mỗi frame trên vùng 480x272 là nguyên nhân chính gây khựng).
  2. Dùng `lv_anim_set_delay(&a, 1)` để animation chạy sau khi `Page`/`SubPage`/`PageGroupBase` tạo xong toàn bộ widget con và gọi `enableRefresh()`, loại bỏ hoàn toàn lỗi che/mất nội dung.
  3. Zoom từ `280x160` -> `480x272` (`200ms`, `lv_anim_path_ease_out`) khi mở, và `480x272` -> `240x136` (`150ms`, `lv_anim_path_ease_in`) khi đóng; khi mở xong gọi `lv_obj_invalidate(obj)`.

## Steps
1. Cập nhật `animatePageZoomOpen` và `animatePageZoomClose` trong `D:\edgetx\radio\src\gui\colorlcd\libui\modal_window.cpp`.
2. Build `cmake --build D:\edgetx\build --target firmware -j`, copy `firmware.uf2` ra `D:\firmware.uf2`.
3. Nạp UF2 qua `COM9` `'z'`, chờ 10s và kiểm tra SWD `'d'` (`CFSR = 0x00000000`).
4. Cập nhật `artifacts/superpowers/execution.md` và `finish.md`.
