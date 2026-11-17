# Brainstorm & Plan: Hiện logo EdgeTX ngay lập tức (~0.4s) trước khi mount thẻ SD (`sdInit()`)

## 1. Brainstorm

### Nguyên nhân gốc rễ
- Trên khởi động nguội / bấm nút `Reset` cứng (`!UNEXPECTED_SHUTDOWN()`), `drawSplash()` ([startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp#L51-L64)) gọi `if (!sdMounted()) sdInit();` và `new StaticImage(...)` **trước khi `BACKLIGHT_ENABLE()` chạy**.
- Khi chưa có thẻ SD hoặc thẻ SD mount chậm, `sdInit()` làm màn hình tối om suốt 5–6 giây trước khi logo kịp bật sáng.

### Giải pháp & Tiêu chí nghiệm thu
- Trong `drawSplash()`: bỏ `if (!sdMounted()) sdInit();` và chỉ kiểm tra `BITMAPS_PATH "/" SPLASH_FILE` khi `sdMounted()` đã sẵn sàng; nếu chưa mount SD thì vẽ ngay logo EdgeTX tích hợp (`__bmp_splash_logo`) để `BACKLIGHT_ENABLE()` bật sáng logo chỉ sau ~0.4 giây, còn `sdInit()` chạy ở bước kế tiếp trong `edgeTxInit()` ([edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp#L1639)) trong khi logo đã hiển thị.

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Cập nhật `drawSplash()` trong [startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp)
- Bỏ `if (!sdMounted()) sdInit();` ở dòng 53.
- Chỉ tạo `StaticImage` khi `sdMounted()`; nếu `!sdMounted()` thì vẽ ngay `__bmp_splash_logo` và gọi `MainWindow::instance()->run()`.

### Bước 2: Build `firmware.uf2` và nạp lên board qua `EDGETX_UF2`
- Build `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` và nạp `D:\firmware.uf2` vào `G:\`.

### Bước 3: Kiểm tra thực tế & Push lên GitHub
- Người dùng bấm `Reset` cứng kiểm tra logo lên nhanh (~0.4–1s) và push commit lên `myfork main`.
