# Brainstorm & Plan: Tăng tốc khởi động EdgeTX trên FanKe FK750M5 (từ ~5s xuống < 1s như TX15)

## 1. Brainstorm

### Nguyên nhân gốc rễ khiến boot mất 4–5 giây (trong khi TX15 chỉ ~1 giây)
1. **Điểm nghẽn lớn nhất — `rtcInit()` chờ timeout thạch anh 32.768 kHz (`LSE`) tới 5,000 ms (5 giây):**
   - Trong [rtc_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/rtc_driver.cpp#L186-L199), `HAL_RCC_OscConfig(&RCC_OscInitStruct)` bật `RCC_LSE_ON` với `LSE_STARTUP_TIMEOUT = 5000U` ([stm32h7xx_hal_conf.h](file:///D:/edgetx/radio/src/targets/common/arm/stm32/stm32h7xx_hal_conf.h#L142)).
   - Nếu mạch FanKe không có hoặc thạch anh 32.768 kHz (`PC14`/`PC15`) không dao động, STM32 sẽ **treo đứng 5 giây** ở `rtcInit()` trên mỗi lần Reset, sau đó tiếp tục chờ `HAL_RTC_WaitForSynchro(&rtc)` thêm một khoảng nữa khi không có xung clock RTC!
2. **Khởi tạo lại `ExtFLASH_Init()` 2 lần trong Bootloader:**
   - Trong [board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp#L126-L154), `boardBLStartCondition()` gọi `ExtFLASH_Init()`, rồi ngay sau đó `boardBLPreJump()` lại gọi `ExtFLASH_Init()` thêm lần nữa.

### Giải pháp & Tiêu chí nghiệm thu
1. Giảm `LSE_STARTUP_TIMEOUT` xuống `200ms` (riêng cho `fk750m5` hoặc trong `stm32h7xx_hal_conf.h`), và trong `rtc_driver.cpp` nếu `LSE` không sẵn sàng sau `200ms` thì **tự động chuyển sang dùng `LSI` (bộ dao động 32 kHz nội của STM32H750)** để `RTC` vẫn chạy bình thường mà không bị treo 5 giây!
2. Tránh gọi lặp `ExtFLASH_Init()` không cần thiết trong `boardBLPreJump()` nếu `boardBLStartCondition()` đã khởi tạo QSPI rồi.
3. Build lại `bootloader.bin` & `firmware.uf2`, nạp lên board và đo thời gian boot thực tế (mục tiêu `< 1 giây` từ lúc Reset tới khi lên màn hình EdgeTX).

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Tối ưu `rtcInit()` (thêm fallback `LSI` & timeout `200ms`) và bỏ init QSPI lặp
- Trong [D:\edgetx\radio\src\targets\fk750m5\CMakeLists.txt](file:///D:/edgetx/radio/src/targets/fk750m5/CMakeLists.txt): thêm `-DLSE_STARTUP_TIMEOUT=200U` cho target `fk750m5` (không ảnh hưởng board khác).
- Trong [rtc_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/rtc_driver.cpp#L186-L199): nếu `HAL_RCC_OscConfig` cho `LSE` thất bại, tự động bật `RCC_LSI_ON` và cấu hình RTC dùng `RCC_RTCCLKSOURCE_LSI` (tránh `HAL_RTC_WaitForSynchro` bị treo).
- Trong [board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp#L149-L158): bỏ gọi lại `ExtFLASH_Init()` thừa trong `boardBLPreJump()` (vì `boardBLStartCondition()` đã gọi ngay trước đó).

### Bước 2: Build lại `bootloader` & `firmware`, nạp lên board
- Build `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`.
- Nạp `D:\bootloader.bin` qua `COM9` (`'f'`) và `D:\firmware.uf2` qua `EDGETX_UF2`.

### Bước 3: Kiểm tra thực tế tốc độ khởi động & Push GitHub
- Kiểm tra thời gian từ lúc Reset tới khi màn hình EdgeTX hiện lên, xác nhận `CFSR = 0`, và push lên `myfork main`.
