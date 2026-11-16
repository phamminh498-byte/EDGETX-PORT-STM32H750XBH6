# Hướng Dẫn Kỹ Thuật: Debug EdgeTX Trên STM32H750 Bằng RP2040 Onboard CMSIS-DAP

## 1. Bản Firmware EdgeTX Debug Đã Biên Dịch
- **File ELF (Chứa toàn bộ Symbol, biến, hàm để GDB bắt lỗi):**
  - Đường dẫn: `D:\edgetx\build\fk750m5\firmware.elf` (Kích thước: 41,517,744 bytes)
- **File nạp UF2 (Kéo thả vào ổ USB khi bật bootloader):**
  - Đường dẫn: `D:\edgetx\build\fk750m5\firmware.uf2` (Kích thước: 2,978,304 bytes)
- **File Binary nạp thẳng qua QSPI:**
  - Đường dẫn: `D:\edgetx\build\fk750m5\firmware_qspi.bin` (Kích thước: 1,283,152 bytes)

---

## 2. Kết Nối Phần Cứng Debug Giữa RP2040 và Bo FanKe STM32H750

Chỉ cần nối đúng **2 sợi dây SWD**:
- **`GP23` trên RP2040** $\longrightarrow$ Chân **`CLK (PA14)`** của bo FanKe STM32H750.
- **`GP24` trên RP2040** $\longrightarrow$ Chân **`DIO (PA13)`** của bo FanKe STM32H750.
- *(GND đã nối chung qua hệ thống nguồn)*.

---

## 3. Cách Bắt Bệnh và Debug Khi EdgeTX Không Chạy

Khi bạn cắm cáp USB Type-C vào RP2040:
1. Trên máy tính Windows sẽ nhận diện thiết bị **CMSIS-DAP Debugger** và một cổng COM ảo.
2. Bạn mở terminal chạy lệnh **OpenOCD** hoặc dùng **VS Code / STM32CubeIDE**:
   ```bash
   openocd -f interface/cmsis-dap.cfg -f target/stm32h7x.cfg
   ```
3. Sau đó mở `arm-none-eabi-gdb` và nạp file ELF:
   ```bash
   arm-none-eabi-gdb D:\edgetx\build\fk750m5\firmware.elf
   (gdb) target extended-remote :3333
   (gdb) monitor reset halt
   (gdb) bt
   ```
   Lệnh `bt` (Backtrace) sẽ in ra ngay tức thì chip đang dừng ở dòng code C++ nào, thanh ghi `PC`, `LR`, và lý do gây lỗi mà không cần phải đoán mò!
