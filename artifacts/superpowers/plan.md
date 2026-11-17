# Brainstorm & Plan: Khôi phục logo khởi động EdgeTX & bật đèn nền ngay khi vẽ xong logo (~0.4s)

## 1. Brainstorm

### Mục tiêu (Goal)
- Người dùng vẫn muốn **hiển thị đầy đủ logo khởi động EdgeTX** (`startSplash()` + `waitSplash()`), nhưng muốn từ lúc cấp nguồn / Reset STM32 tới lúc **hiện logo phải thật nhanh** (như TX15).
- Hiện tại chúng ta đã rút ngắn `boardInit()` (`LSE` + `I2C`) xuống chỉ còn **~0.35s**, nhưng:
  1. Trong [startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp#L89-L111) đang có 2 dòng `return;` bypass `startSplash()` và `waitSplash()`.
  2. Trong [edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp#L1583-L1615), `BACKLIGHT_ENABLE()` chỉ được gọi **sau** `storageReadRadioSettings(false)` (có thể bị trễ thêm do `sdInit()`), khiến màn hình vẫn tối thêm một lúc dù logo đã vẽ xong.

### Tiêu chí nghiệm thu
1. Khôi phục `startSplash()` và `waitSplash()` để hiển thị logo khởi động EdgeTX bình thường.
2. Bật `BACKLIGHT_ENABLE()` ngay sau `startSplash()` trong `edgetx.cpp` để logo sáng lên ngay lập tức (~0.4s sau Reset).
3. Build `D:\firmware.uf2`, nạp lên board, kiểm tra thực tế và push lên GitHub (`myfork main`).

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Khôi phục logo khởi động & bật đèn nền sớm ngay sau `startSplash()`
- Trong [startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp#L89-L112): bỏ 2 dòng `return;` bypass trong `startSplash()` và `waitSplash()`.
- Trong [edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp#L1582-L1586): gọi `backlightEnable(BACKLIGHT_LEVEL_MAX)` (hoặc `BACKLIGHT_ENABLE()` với độ sáng mặc định) ngay sau `startSplash()` để logo hiện ra lập tức, trước khi đọc SD (`storageReadRadioSettings`).

### Bước 2: Build `firmware.uf2` và nạp lên board qua `EDGETX_UF2`
- Build `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` và nạp `D:\firmware.uf2` vào `G:\`.

### Bước 3: Kiểm tra thực tế & Push lên GitHub
- Xác nhận logo EdgeTX hiện nhanh sau Reset, vào màn hình chính ổn định, và push commit lên `myfork main`.
