# Brainstorm & Plan: Cập nhật chân SWD RP2040 (GP2/GP3) & Bổ sung tính năng đọc PC/Regs qua SWD

## 1. Brainstorm
- **Mục tiêu (Goal):**
  1. Đổi chân SWD trên RP2040 từ `GP23`/`GP24` sang **`GP2` (`SWCLK` -> `PA14`)** và **`GP3` (`SWDIO` -> `PA13`)** để nằm ngay sát `GP4` (`SDA`) và `GP5` (`SCL`).
  2. Tách hoặc chuyển chân điều khiển `MAX98357A` (`MAX_GAIN_PIN`, `MAX_SD_PIN`) sang chân khác (`GP22`, `GP26`) để không đụng `GP2`/`GP3` khi Core 0 chạy `loop()`.
  3. Nâng cấp `SWD_BitBang` trong `D:\rp2040_i2c_emulator\src\swd_dap.h` để không chỉ đọc `DP-IDCODE`, mà còn đọc được trực tiếp:
     - Thanh ghi `PC` (Program Counter), `LR`, `SP`, `XPSR` của nhân Cortex-M7 trên STM32H750!
     - Thanh ghi báo lỗi `SCB->CFSR` (`0xE000ED28`), `SCB->HFSR` (`0xE000ED2C`), `SCB->BFAR` (`0xE000ED38`), và `_reboot_cmd` (`0x2001FFFC`)!
     - Hỗ trợ lệnh Reset STM32 từ xa ngay qua cổng COM của RP2040!
- **Ràng buộc (Constraints):**
  - Core 0 vẫn đảm bảo giả lập I2C (`0x74`, `0x75`, `0x18`) trên `GP4` (SDA) và `GP5` (SCL).
  - Core 1 điều khiển `GP2` (SWCLK) và `GP3` (SWDIO) mà không bị Core 0 ghi đè.
- **Rủi ro (Risks):**
  - Nếu `update_max98357a_volume()` ở Core 0 vẫn dùng `GP2`/`GP3`, nó sẽ ghi đè chân SWD. Cần chuyển `MAX_GAIN_PIN` và `MAX_SD_PIN` sang chân không dùng hoặc vô hiệu hóa khi đang dùng `GP2`/`GP3` làm SWD.
- **Tiêu chí nghiệm thu (Acceptance Criteria):**
  - Build thành công `D:\rp2040_edgetx_emulator.uf2`.
  - Kết nối `GP2 -> PA14`, `GP3 -> PA13`, `GP4 -> PG7`, `GP5 -> PG3`, `GND -> GND` đọc được `IDCODE`, `PC`, `LR`, `CFSR` của STM32H750.

---

## 2. Kế hoạch thực hiện (Step-by-step Plan)
1. **Bước 1:** Cập nhật [swd_dap.h](file:///D:/rp2040_i2c_emulator/src/swd_dap.h):
   - Đặt `#define SWCLK_PIN 2` và `#define SWDIO_PIN 3`.
   - Thêm hàm đọc/ghi thanh ghi DP/AP (`swd_transfer`), khởi tạo AHB-AP (`CSW`, `TAR`, `DRW`) của STM32H750 (AP0 / AP1) để đọc bất kỳ địa chỉ bộ nhớ 32-bit nào (`read_mem32`, `write_mem32`) và đọc thanh ghi CPU (`DHCSR`, `DCRSR`, `DCRDR`, `PC`, `LR`, `SP`, `CFSR`, `HFSR`).
2. **Bước 2:** Cập nhật [main.cpp](file:///D:/rp2040_i2c_emulator/src/main.cpp):
   - Chuyển `MAX_GAIN_PIN` và `MAX_SD_PIN` khỏi `GP2`/`GP3` để giải phóng hoàn toàn `GP2`/`GP3` cho SWD.
   - Thêm các lệnh debug trên Serial (`r` = đọc IDCODE + PC/LR/SP/CFSR, `d` = dump trạng thái lỗi & bộ nhớ STM32H750, `x` = reset STM32H750 qua SWD).
3. **Bước 3:** Biên dịch với PlatformIO và xuất file `D:\rp2040_edgetx_emulator.uf2`.
4. **Bước 4:** Kiểm tra (Verification): xác nhận build sạch 100% và file `.uf2` sẵn sàng nạp.
