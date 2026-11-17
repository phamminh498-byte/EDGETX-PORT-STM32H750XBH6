# Brainstorm & Plan: Ép LVGL render logo EdgeTX ngay lập tức bằng `lv_refr_now(nullptr)`

## 1. Brainstorm
- `MainWindow::instance()->run()` gọi `lv_timer_handler()`, nhưng ngay sau `initLvgl()` chưa đủ chu kỳ `LV_DISP_DEF_REFR_PERIOD` nên LVGL bỏ qua lần vẽ đầu tiên.
- Framebuffer vẫn đen (`0x0000`) suốt 5 giây trong lúc `luaInitThemesAndWidgets()` và `storageReadAll()` chạy, mãi đến `waitSplash()` mới được vẽ.
- Gọi `lv_refr_now(nullptr);` ở cuối `drawSplash()` ([startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp#L83)) sẽ ép LVGL vẽ và flush logo EdgeTX ra LTDC ngay lập tức (~0.35–0.5s sau Reset/cấp nguồn).

## 2. Kế hoạch thực hiện
1. Thêm `lv_refr_now(nullptr);` sau `MainWindow::instance()->run();` trong `drawSplash()` ([startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)).
2. Build `D:\firmware.uf2` và nạp qua `EDGETX_UF2`.
3. Kiểm tra thực tế khi bấm `Reset` cứng và push lên `myfork main`.
