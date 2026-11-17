# Brainstorm & Plan: Sửa giá trị `currentBacklightBright = 0` khi bật đèn nền sớm sau `startSplash()`

## 1. Brainstorm
- `BACKLIGHT_ENABLE()` trong [board.h](file:///D:/edgetx/radio/src/boards/fk750m5/board.h#L191-L195) tính `backlightEnable(BACKLIGHT_LEVEL_MAX - currentBacklightBright)`.
- Đặt `currentBacklightBright = BACKLIGHT_LEVEL_MAX` (`100`) khiến `100 - 100 = 0` (tắt đèn nền) suốt thời gian đọc SD / Lua / models khi khởi động nguội / Reset cứng.
- Sửa thành `currentBacklightBright = requiredBacklightBright = 0;` trong [edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp#L1586) để bật sáng logo ngay lập tức (~0.4s).

## 2. Kế hoạch thực hiện
1. Sửa `BACKLIGHT_LEVEL_MAX` -> `0` tại dòng 1586 của [edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp).
2. Build `firmware.uf2` và nạp qua `EDGETX_UF2`.
3. Kiểm tra & push lên `myfork main`.
