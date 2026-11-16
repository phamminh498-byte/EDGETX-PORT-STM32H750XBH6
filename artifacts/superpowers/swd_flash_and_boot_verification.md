# Báo Cáo Nạp & Khởi Chạy Thành Công EdgeTX trên FanKe FK750M5-XBH6 qua RP2040 SWD

## 1. Tóm tắt kết quả
- **Giao tiếp SWD từ RP2040 (`COM9`, `GP2=SWCLK->PA14`, `GP3=SWDIO->PA13`):**
  - Đọc thành công `DP-IDCODE = 0x6BA02477`, `AP[0] = 0x84770001` (AXI-AP), `AP[1] = 0x84770001` (Cortex-M7 AHB-AP), `AP[2] = 0x54770002` (APB-AP).
- **Chẩn đoán nguyên nhân màn hình trắng trước đó:**
  - Khi nạp qua cáp USB DFU, lệnh `-rst` không có hiệu lực trên DFU và bản `firmware.uf2` cũ trong QSPI (`0x90000000`) còn xung đột chân `PG2` (`FMC_A12` SDRAM) khiến CPU bị `HardFault` (`CFSR = 0x00018201`, `HFSR = 0x40000000`) ngay khi `keysInit()` cấu hình lại `PG2`.
- **Nạp trực tiếp `D:\bootloader.bin` & `D:\firmware.uf2`:**
  1. Tích hợp bộ nạp Flash nội STM32H750 (`FLASH_KEYR1`/`FLASH_CR1` Bank 1 Sector 0 @ `0x08000000`) trực tiếp vào firmware RP2040 (`swd_dap.h` lệnh `'f'`).
  2. Nạp thành công `53,568 bytes` `D:\bootloader.bin` vào `0x08000000` qua SWD và reset vào **UF2 Bootloader** (`PC = 0x00000DD0` trong `bootloaderUF2()`).
  3. Windows tự động nhận ổ đĩa **`G:\` (`EDGETX_UF2`)** và thẻ nhớ **`F:\`**.
  4. Chép tự động `D:\firmware.uf2` (`2,882,048 bytes`) vào `G:\firmware.uf2` trong `10.0 giây`.
- **Xác minh Firmware EdgeTX đang chạy ổn định trên SDRAM (`0xC0000000`):**
  - Tag nhận diện tại `0xC0000000`: `"edgetx-fk750m5-p..."` (`0x65676465`, `0x662D7874`, `0x3035376B`, `0x702D356D`).
  - `PC = 0xC000E1F4` / `0xC000E1F8` (`prvIdleTask` - FreeRTOS Scheduler đang chạy mượt mà).
  - `CFSR = 0x00000000`, `HFSR = 0x00000000`, `MMFAR = 0x00000000`, `BFAR = 0x00000000` (Không có bất kỳ lỗi BusFault/MemManage/HardFault nào!).

## 2. Các lệnh điều khiển SWD trên RP2040 (`COM9` @ `115200` baud)
- `'r'`: Kiểm tra kết nối SWD (`DP-IDCODE`).
- `'d'`: Dump toàn bộ thanh ghi Cortex-M7 (`PC`, `LR`, `SP`, `VTOR`, `CFSR`, `HFSR`, Stack).
- `'m'`: Đọc bộ nhớ tại `0x08000000` (Internal Flash), `0x2001FFF0` (`_reboot_cmd`), `0x90000000` (QSPI Flash), `0xC0000000` (SDRAM).
- `'z'`: Xóa `_reboot_cmd` và reset STM32H750 vào màn hình **UF2 Bootloader** (tự động mount ổ `EDGETX_UF2`).
- `'b'`: Ghi `_reboot_cmd = 0xCAFEDEAD` và reset STM32H750 nhảy thẳng vào **EdgeTX Firmware**.
- `'f'`: Nạp trực tiếp file `.bin` vào Internal Flash `0x08000000` qua SWD.

## 3. Đánh giá (Review Pass)
- **Blocker:** Không có.
- **Major:** Không có.
- **Minor:** Khi bấm nút Reset cứng trên mạch FanKe (vì chưa hàn nút `PA15`), mạch sẽ vào màn hình UF2 Bootloader theo thiết kế; có thể rút cáp USB hoặc gửi lệnh `'b'` qua `COM9` để nhảy vào Firmware bất kỳ lúc nào (hoặc nếu bạn muốn bấm Reset cứng vào thẳng Firmware luôn thì mình có thể đổi mặc định sang vào thẳng Firmware và chỉ vào Bootloader khi gửi lệnh `'z'` qua RP2040).
- **Nit:** Không có.
