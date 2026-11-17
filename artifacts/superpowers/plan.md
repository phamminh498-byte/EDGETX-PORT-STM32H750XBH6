# Brainstorm & Plan: Sửa lỗi gọi lặp `ExtFLASH_Init()` gây treo `5,000 ms` trong Bootloader khi Reset cứng

## 1. Brainstorm

### Nguyên nhân gốc rễ (Đã chứng minh qua `BL:5112 ms SP:161 ms`)
- Trên Reset cứng / cấp nguồn nguội:
  1. `boardBLStartCondition()` ([board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp#L126)) gọi `ExtFLASH_Init()` lần 1, đưa `QUADSPI` vào Memory-Mapped Mode (`QUADSPI_CCR_FMODE`, khiến bit `BUSY` giữ mức `1`).
  2. `boardBLPreJump()` ([board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp#L153)) gọi `ExtFLASH_Init()` lần 2 $\rightarrow$ `HAL_QSPI_Init()` chờ cờ `BUSY` về `0` hết đúng **`HAL_QSPI_TIMEOUT_DEFAULT_VALUE = 5000 ms`**!
- Cộng thêm `SDRAM_Init()` (`100 ms`) + `delay_ms(10)` (`10 ms`) = **`5,112 ms`** đúng như ảnh chụp thực tế!

### Tiêu chí nghiệm thu
1. `boardBLPreJump()` chỉ gọi `ExtFLASH_Init()` khi `QUADSPI` chưa ở chế độ Memory-Mapped (`(QUADSPI->CCR & QUADSPI_CCR_FMODE) != QUADSPI_CCR_FMODE`).
2. Dọn sạch code đo tạm `BL/SP` trong `board.cpp`, `edgetx.cpp`, `startup_shutdown.cpp`.
3. Build `bootloader.bin` & `firmware.uf2`, nạp lên board, xác nhận Reset cứng bật logo trong `< 0.5 giây`, và push lên `myfork main`.

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Sửa `boardBLPreJump()` trong `board.cpp` và dọn code đo tạm
- Trong [board.cpp](file:///D:/edgetx/radio/src/boards/fk750m5/board.cpp): bọc `if ((QUADSPI->CCR & QUADSPI_CCR_FMODE) != QUADSPI_CCR_FMODE) { ExtFLASH_Init(); }` và bỏ ghi `0x2001FFF8`.
- Trong [edgetx.cpp](file:///D:/edgetx/radio/src/edgetx.cpp) và [startup_shutdown.cpp](file:///D:/edgetx/radio/src/gui/colorlcd/startup_shutdown.cpp): bỏ `g_boot_sp_ms` và dòng `BL:... SP:...`.

### Bước 2: Build `bootloader` & `firmware`, nạp lên board
- Build `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`.
- Nạp `D:\bootloader.bin` qua `COM9` (`'f'`) và `D:\firmware.uf2` qua `EDGETX_UF2`.

### Bước 3: Kiểm tra thực tế & Push GitHub
- Xác nhận CPU chạy sạch (`CFSR = 0`), Reset cứng lên logo tức thì (`< 0.5s`), và push lên `myfork main`.
