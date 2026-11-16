# Kế Hoạch Kích Hoạt Cảm Ứng Màn Hình (GT911 / FT5x06 Software I2C) & Giả Lập Phím Qua RP2040

## 1. Brainstorm (Mục tiêu, Ràng buộc, Rủi ro, Tiêu chí nghiệm thu)
- **Mục tiêu:**
  1. Kích hoạt cảm ứng điện dung trên màn hình 4.3" (`LCD2` 40-pin FPC) của mạch **FanKe FK750M5-XBH6**.
  2. Giải quyết xung đột chân `PI10` (`TOUCH_RST`) và `PI11` (`TOUCH_INT`) đang bị khai báo trùng làm `led_blue_gpio` và `led_green_gpio` trong `fk750m5.json`.
  3. Viết driver **Software I2C (Bit-bang)** cho cảm ứng trên đúng 2 chân nội bộ của cáp FPC `LCD2`: **`PG3` (`TOUCH_SCLK` - Pin 39)** và **`PG7` (`TOUCH_SDA` - Pin 40)** (để không đụng tới Hardware `I2C4` `PD12`/`PD13` đang giao tiếp với RP2040).
  4. Hỗ trợ tự động nhận diện cả 2 địa chỉ I2C của chip GT911 (`0x14` và `0x5D`) cũng như FT5x06/FT5426 (`0x38` - một số màn hình 4.3" FanKe dùng GT911 hoặc FT5x06).
- **Ràng buộc:**
  - Không thay đổi cấu hình LTDC ST7282 480x272 đã chạy chuẩn.
  - Không ảnh hưởng tới SDRAM (`0xC0000000`) và QSPI (`0x90000000`).
- **Rủi ro & Phát hiện quan trọng:**
  - Trong `fk750m5.json` (dòng 383–384), `led_green_gpio` và `led_blue_gpio` đang gán vào **`GPIO_PIN(GPIOI, 11)`** và **`GPIO_PIN(GPIOI, 10)`** — trùng 100% với **`TOUCH_INT` (`PI11`)** và **`TOUCH_RST` (`PI10`)** trên cáp màn hình `LCD2`! Nếu không sửa, timer `TIM7` của `status_leds` sẽ liên tục kéo `PI10`/`PI11` làm liệt cảm ứng!
  - Ta sẽ chuyển `led_red_gpio` sang `PC13` (LED1 trên mạch FanKe) và bỏ `PI10`/`PI11` khỏi `status_leds`.
- **Tiêu chí nghiệm thu:**
  - Chạm vào nút `"Press any key to skip"` hoặc các biểu tượng trên màn hình EdgeTX nhận cảm ứng ngay lập tức.

## 2. Kế hoạch Thực hiện Từng Bước (Step-by-Step Plan)

### Bước 1: Giải phóng chân `PI10` (`TOUCH_RST`) & `PI11` (`TOUCH_INT`) trong `fk750m5.json`
- File: [fk750m5.json](file:///D:/edgetx/radio/src/boards/hw_defs/fk750m5.json)
- Đổi `status_leds`: dùng `GPIO_PIN(GPIOC, 13)` cho LED trên board và đặt `led_green_gpio` / `led_blue_gpio` thành `null` để `ledInit()` và `TIM7` không cướp chân `PI10`/`PI11` của màn hình cảm ứng.

### Bước 2: Triển khai Software I2C (`PG3` = SCL, `PG7` = SDA) trong `tp_gt911.cpp` và bật `touchPanelInit()`
- File: [tp_gt911.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/tp_gt911.cpp) và [board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp)
- Viết bộ giao tiếp Software I2C chuẩn Open-Drain trên `PG3` (`SCL`) & `PG7` (`SDA`) (có sẵn trở kéo lên 4.7k `R23`, `R24` trên board FanKe).
- Tự động dò địa chỉ GT911 ở cả `0x14` và `0x5D` (và fallback đọc polling nếu chân `INT` không phát xung cạnh lên).
- Mở lại `touchPanelInit();` trong `boardInit()` tại [board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp#L211).

### Bước 3: Biên dịch và Tự động nạp `D:\firmware.uf2` qua ổ `EDGETX_UF2`
- Build lại `firmware.uf2` và dùng RP2040 SWD (`'z'`) đưa mạch vào UF2 Bootloader, tự động copy `D:\firmware.uf2` sang `G:\` và khởi động lại vào Firmware.
- Kiểm tra trạng thái hoạt động qua SWD (`COM9`).
