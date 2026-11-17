# Brainstorm & Plan: Tối ưu `I2C_Compute_SCLL_SCLH` & bỏ vẽ Splash thừa để boot nhanh như TX15

## 1. Brainstorm

### Phát hiện từ đo `PC` trực tiếp qua SWD
- Tại `t = 500 ms` sau Reset, CPU vẫn đang kẹt trong `stm32_i2c_init()` (`I2C_Compute_SCLL_SCLH` tại [stm32_i2c_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/stm32_i2c_driver.cpp#L334)) do vòng lặp vét cạn `16 x 256 x 256` (~1.05 triệu lần) không có `break` / `return` sớm.
- Tại `t = 2,500 ms`, LVGL vẫn đang dựng giao diện sau khi `startSplash()` vẽ Splash rồi `waitSplash()` lại hủy ngay.

### Tiêu chí nghiệm thu
1. `I2C_Compute_SCLL_SCLH()` cho kết quả **giống hệt 100%** nhưng dừng ngay khi `tscl > clk_max` (vì `tscl` tăng đơn điệu theo `sclh`) hoặc khi `error == 0`.
2. `startSplash()` không vẽ màn hình Splash thừa khi `waitSplash()` đang bỏ qua.
3. Thời gian boot từ Reset đến màn hình chính EdgeTX giảm rõ rệt, `firmware.uf2` nạp thành công và push lên GitHub.

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Tối ưu `stm32_i2c_driver.cpp` và `startup_shutdown.cpp`
- Sửa `I2C_Compute_SCLL_SCLH()` trong [stm32_i2c_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/stm32_i2c_driver.cpp#L340-L360): thêm `if (tscl > clk_max) break;` và `if (error == 0) return count;`.
- Sửa `startSplash()` trong [startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp#L89-L96): return sớm vì `waitSplash()` đang bỏ qua.

### Bước 2: Build `firmware.uf2` và nạp lên board qua `EDGETX_UF2`
- Build `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` và nạp `D:\firmware.uf2`.

### Bước 3: Đo lại thời gian khởi động qua SWD & Push lên GitHub
- Lấy mẫu `PC` sau Reset (`500ms`, `1000ms`, `1500ms`) và push commit lên `myfork main`.
