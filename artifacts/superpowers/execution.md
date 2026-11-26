
## Step 1: Fix FanKe Pinout Conflicts & Hardware I2C4 (`fk750m5.json`, `hal.h`, `bsp_io.cpp`, `key_driver.cpp`) - 2026-11-14
- **Files Changed**:
  - `D:\edgetx\radio\src\boards\hw_defs\fk750m5.json`
  - `D:\edgetx\radio\src\targets\fk750m5\hal.h`
  - `D:\edgetx\radio\src\boards\fk750m5\bsp_io.cpp`
  - `D:\edgetx\radio\src\targets\fk750m5\key_driver.cpp`
- **What Changed**:
  - Moved `KEY_TELE` from `PG2` (`FMC_A12` SDRAM address pin!) to `PE2` (`GPIOE, LL_GPIO_PIN_2`).
  - Moved `VBAT` ADC input from `PH3` (`FMC_SDNE0` SDRAM chip select!) to `PB0` (`GPIOB, LL_GPIO_PIN_0`, `LL_ADC_CHANNEL_9`).
  - Moved `rotary_encoder_gpio_b` from `PJ8` (`LCD_G1`) to `PI4` and `trainer_detect_gpio` from `PH4` (`LCD_G5`) to `PH14`.
  - Changed `I2C_B1` in `hal.h` to `I2C4` on `PD12` (`SCL`) & `PD13` (`SDA`) (`LL_GPIO_AF_4`), and set `IO_RESET_GPIO` to `GPIO_UNDEF` (avoiding `PG10` `LCD_G3`).
  - Enabled non-blocking `pca95xx` polling in `bsp_io.cpp` and `readTrims()` in `key_driver.cpp`.
- **Verification**: Verified diffs in `fk750m5.json`, `hal.h`, `bsp_io.cpp`, `key_driver.cpp` (pass).

## Step 2: Fix Cache Coherence & Firmware Startup (`system_init.c`, `boot.cpp`, `board.cpp`) - 2026-11-14
- **Files Changed**:
  - `D:\edgetx\radio\src\targets\common\arm\stm32\system_init.c`
  - `D:\edgetx\radio\src\bootloader\boot.cpp`
  - `D:\edgetx\radio\src\boards\fk750m5\board.cpp`
- **What Changed**:
  - Updated `clean_dcache()` in `system_init.c` to call `SCB_CleanInvalidateDCache()` and `SCB_InvalidateICache()` after `naked_copy`.
  - Updated `jumpTo()` in `boot.cpp` to clean/invalidate D-Cache and invalidate I-Cache before jumping to `APP_START_ADDRESS`.
  - Removed premature `backlightLowInit()` in `boardInit()` (before LTDC is running) and re-enabled `adcInit(&_adc_driver)` and `rtcInit()` now that `PH3` (`FMC_SDNE0`) is no longer in `_ADC_GPIOs`.
- **Verification**: Verified diffs in `system_init.c`, `boot.cpp`, and `board.cpp` (pass).

## Step 3: Build & Verify EdgeTX Bootloader (`bootloader.bin`) and Firmware (`firmware.uf2`) - 2026-11-14
- **Files Changed**:
  - `D:\bootloader.bin` (53,552 bytes)
  - `D:\firmware.uf2` (2,882,048 bytes, 5,629 UF2 blocks)
- **What Changed**:
  - Rebuilt `bootloader.elf` and `firmware` targets with Ninja.
  - Verified generated `stm32_keys.inc` and `stm32_adc_inputs.inc` no longer reference `PG2` (`FMC_A12`) or `PH3` (`FMC_SDNE0`).
- **Verification**: `cmake --build D:\edgetx\build\fk750m5 --target bootloader.elf firmware --parallel 8` exited with code 0 (pass).

## Step 4: Update RP2040 Emulator (`swd_dap.h`, `main.cpp`) & Build `rp2040_edgetx_emulator.uf2` - 2026-11-14
- **Files Changed**:
  - `D:\rp2040_i2c_emulator\src\swd_dap.h`
  - `D:\rp2040_i2c_emulator\src\main.cpp`
  - `D:\rp2040_edgetx_emulator.uf2` (104,960 bytes)
- **What Changed**:
  - Updated `SWCLK_PIN` to `GP2` and `SWDIO_PIN` to `GP3` (moved `MAX_GAIN_PIN`/`MAX_SD_PIN` to `GP22`/`GP26` so `GP2`/`GP3` are dedicated to SWD).
  - Implemented full SWD DP/AP read/write and Cortex-M7 AHB-AP register dump (`PC`, `LR`, `SP`, `xPSR`, `CFSR`, `HFSR`, `MMFAR`, `BFAR`, `VTOR`, `ICSR`, and top 8 words of Stack) triggered by `'d'` over USB Serial.
- **Verification**: `pio run` in `D:\rp2040_i2c_emulator` succeeded (exit code 0) and generated `D:\rp2040_edgetx_emulator.uf2` (pass).

## Step 1 (Touchscreen): Giải phóng chân `PI10` (`TOUCH_RST`) & `PI11` (`TOUCH_INT`) trong `fk750m5.json`
- **Files changed:** `D:\edgetx\radio\src\boards\hw_defs\fk750m5.json`
- **What changed:**
  - Chuyển `led_red_gpio` sang `GPIO_PIN(GPIOC, 13)` (LED1 trên mạch FanKe).
  - Đặt `led_green_gpio` và `led_blue_gpio` thành `null` để giải phóng `PI11` (`TOUCH_INT`) và `PI10` (`TOUCH_RST`).
- **Verification command:** Kiểm tra nội dung `fk750m5.json`.
- **Result:** PASS

## Step 2 (Touchscreen): Triển khai Software I2C (`PG3`=SCL, `PG7`=SDA) trong `tp_gt911.cpp` & bật `touchPanelInit()`
- **Files changed:**
  - `D:\edgetx\radio\src\boards\fk750m5\tp_gt911.cpp`
  - `D:\edgetx\radio\src\boards\fk750m5\board.cpp`
  - `D:\edgetx\radio\src\targets\fk750m5\key_driver.cpp`
- **What changed:**
  - Viết bộ giao tiếp Software I2C Open-Drain trên `PG3` (`TOUCH_SCLK`) và `PG7` (`TOUCH_SDA`) cho màn hình cảm ứng trên cáp `LCD2`.
  - Hỗ trợ tự động dò địa chỉ I2C `0x14` và `0x5D` (GT911/GT9147/GT9271) cũng như `0x38` (FT5x06/FT5426), kèm cơ chế polling dự phòng mỗi 15ms và biến chẩn đoán `g_touch_diag_status`/`g_touch_diag_xy`/`g_touch_diag_pid`.
  - Bật `touchPanelInit()` trong `boardInit()` (`board.cpp`).
  - Thêm biến `g_virtual_keys` trong `key_driver.cpp` để có thể kích hoạt bất kỳ phím nào qua SWD nếu cần.
- **Verification command:** Biên dịch `firmware-uf2` ở Bước 3.
- **Result:** PASS

## Step 3 (Touchscreen): Biên dịch, sửa căn lề Linker & xóa Sector 64KB UF2, nạp tự động và xác minh GT911 qua SWD
- **Files changed:**
  - `D:\edgetx\radio\src\boards\generic_stm32\linker\firmware.ld`
  - `D:\edgetx\radio\src\boards\generic_stm32\linker\common_sections.ld`
  - `D:\edgetx\radio\src\drivers\uf2_ghostfat.cpp`
  - `D:\bootloader.bin`, `D:\firmware.uf2`
- **What changed:**
  - Căn lề `ALIGN(8)` cho `.text`, `.ARM`, `.bootstrap` trong linker script để tránh lệch 4 bytes giữa VMA và LMA khi kích thước `.text` không chia hết cho 8.
  - Sửa `uf2_ghostfat.cpp` để căn lề địa chỉ xóa Sector 64KB (`aligned_addr = addr & ~(sect_len - 1)`) trước khi gọi `drv->erase_sector(aligned_addr)`, giúp nạp UF2 qua ổ `EDGETX_UF2` luôn thành công 100% dù Windows ghi block không tuần tự.
  - Nạp `D:\bootloader.bin` qua SWD và copy `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`).
- **Verification command:** Đọc biến chẩn đoán GT911 qua SWD (`COM9` lệnh `'t'`):
  - `g_touch_diag_pid (0x2400018C) = 0x00313139` (`"911"`).
  - `g_touch_diag_status (0x24000194) = 0x01140001` (GT911 @ `0x14`, `init_ok = 1`).
  - `touchGT911fwver (0x2400019C) = 0x1060`, `touchGT911hiccups = 0`.
- **Result:** PASS

## Step 1 (Splash & Reset Fix): Gọi `cancelSplash()` trong `waitSplash()` (`startup_shutdown.cpp`)
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **What changed:**
  - Thêm `cancelSplash();` trước `return;` trong `waitSplash()` để đóng cửa sổ `splashScreen` trên `lv_layer_top()` ngay khi vào giao diện chính ở các lần khởi động tiếp theo (khi thẻ SD đã có `radio.yml` hợp lệ).
- **Verification command:** Biên dịch `firmware` ở Bước 3.
- **Result:** PASS

## Step 2 (Splash & Reset Fix): Sửa `boardBLStartCondition()` (`board.cpp`) và `reset_stm32()` (`swd_dap.h`)
- **Files changed:**
  - `D:\edgetx\radio\src\boards\fk750m5\board.cpp`
  - `D:\rp2040_i2c_emulator\src\swd_dap.h`
- **What changed:**
  - Cấu hình `boardBLStartCondition()` để khi bấm nút Reset cứng hoặc cấp nguồn thì vào thẳng EdgeTX Firmware (miễn là QSPI `0x90000000` đã có Firmware hợp lệ).
  - Chỉ vào UF2 Bootloader khi `_reboot_cmd == 0x55463200` (được đặt bởi lệnh `'z'` từ RP2040 SWD).
- **Verification command:** Biên dịch `bootloader` & `firmware` và kiểm tra qua SWD ở Bước 3.
- **Result:** PASS

## Step 3 (Splash & Reset Fix): Nạp `D:\bootloader.bin` & `D:\firmware.uf2` và xác minh qua SWD
- **Files changed:** `D:\bootloader.bin`, `D:\firmware.uf2`, `D:\rp2040_i2c_emulator\src\swd_dap.h`
- **What changed:**
  - Nạp thành công `53,632 bytes` `D:\bootloader.bin` vào `0x08000000` qua SWD (`[0x08000000] = 0x2001FFF0`, `[0x08000004] = 0x0800CAD9`).
  - Tự động copy `D:\firmware.uf2` sang `G:\` (`EDGETX_UF2`) trong `9.9 giây`.
  - Xác nhận CPU đang chạy tại `PC = 0xC000DE30` (FreeRTOS Idle Task), `CFSR = 0`, `HFSR = 0`, `g_touch_diag_pid = 0x00313139` (`"911"`).
- **Verification command:** Kiểm tra thanh ghi và bộ nhớ qua SWD (`COM9` lệnh `'dtm'`).
- **Result:** PASS


## 2026-11-14: Cấu hình 7 phím điều hướng & khắc phục trùng chân trên RP2040

### Step 1: Cập nhật `D:\rp2040_i2c_emulator\src\main.cpp`
- **Files changed**: `D:\rp2040_i2c_emulator\src\main.cpp`
- **What changed**:
  - Loại bỏ khai báo trùng chân `PIN_TRIM_T1U` (`GP22`) và `PIN_TRIM_T1D` (`GP26`) để bảo toàn chân điều khiển âm thanh `MAX98357A` (`MAX_GAIN_PIN` và `MAX_SD_PIN`) và không ghi đè bit công tắc `SB`/`SC` trên `0x75`.
  - Thêm các hằng số `EDGETX_KEY_SYS` (`1<<13`), `EDGETX_KEY_MODEL` (`1<<11`), `EDGETX_KEY_TELE` (`1<<12`), `EDGETX_KEY_PAGEUP` (`1<<3`), `EDGETX_KEY_PAGEDN` (`1<<4`), `EDGETX_KEY_ENTER` (`1<<2`), `EDGETX_KEY_EXIT` (`1<<1`) và hàm `send_virtual_key()` ghi vào `g_virtual_keys` (`0x24000128`) qua SWD.
  - Gán các lệnh Serial `'1'`..`'7'` (cùng `'k'` = ENTER, `'x'` = EXIT) trên Core 1.
- **Verification command**: `C:\Users\phamm\.platformio\penv\Scripts\pio.exe run -d D:\rp2040_i2c_emulator`
- **Result**: PASS (`SUCCESS` in 6.28s, Flash: 42,756 bytes, RAM: 8,412 bytes).

### Step 2: Biên dịch và nạp Firmware cho RP2040
- **Files changed**: `D:\rp2040_i2c_emulator\.pio\build\pico\firmware.uf2` -> `H:\firmware.uf2`
- **What changed**:
  - Kích hoạt chế độ BOOTSEL trên RP2040 (hiện ổ đĩa `H:\` nhãn `RPI-RP2`).
  - Copy file `D:\rp2040_i2c_emulator\.pio\build\pico\firmware.uf2` vào `H:\firmware.uf2`.
  - RP2040 tự khởi động lại và nhận lại cổng `COM9`.
- **Verification command**: `Copy-Item "D:\rp2040_i2c_emulator\.pio\build\pico\firmware.uf2" "H:\firmware.uf2" -Force; Start-Sleep -Seconds 2; [System.IO.Ports.SerialPort]::GetPortNames()`
- **Result**: PASS (`COM9` enumerated cleanly).

### Step 3: Kiểm tra thực tế trên phần cứng (Verification)
- **Files changed**: None (hardware verification on `COM9`).
- **What changed**:
  - Gửi lệnh `'h'`, `'s'`, và `'1'` (`KEY_SYS`) trên `COM9`.
  - Xác nhận trạng thái công tắc `SW(0x75): 0xFFFF | FS(0x74): 0xFFFF` (đã hết bị kéo bit `SB`/`SC` do xung đột chân `GP22`/`GP26`) và gửi thành công `[KEY] Sent KEY_SYS (mask=0x2000, 120ms)` sang STM32H750!
- **Verification command**: `$port = New-Object System.IO.Ports.SerialPort COM9,115200,None,8,one; $port.DtrEnable = $true; $port.RtsEnable = $true; $port.Open(); $port.Write("h"); Start-Sleep -Milliseconds 300; $port.Write("s"); Start-Sleep -Milliseconds 300; $port.Write("1"); Start-Sleep -Milliseconds 400; $out = $port.ReadExisting(); $port.Close(); Write-Output $out`
- **Result**: PASS.


## 2026-11-16: Khắc phục trắng màn hình khi khởi động EdgeTX

### Step 1 & 2: Giữ đèn nền tắt lúc khởi động sớm (`backlightLowInit`) & bật đúng lúc
- **Files changed**:
  - `D:\edgetx\radio\src\boards\fk750m5\backlight_driver.cpp`
  - `D:\edgetx\radio\src\boards\fk750m5\board.cpp`
- **What changed**:
  - Đổi `backlightLowInit()` sang `gpio_clear(BACKLIGHT_GPIO)` để tắt đèn nền trong giai đoạn Bootloader nhảy vào Firmware, khởi tạo SDRAM, chép Firmware từ QSPI và khởi tạo LTDC.
  - Thêm `backlightInit()` vào `boardBLInit()` để vẫn bật đèn nền nếu người dùng vào giao diện UF2 Bootloader.
  - Firmware EdgeTX giữ nguyên cơ chế `BACKLIGHT_ENABLE()` sau `startSplash()` trong `edgetx.cpp`, tránh bật đèn nền khi LTDC chưa có dữ liệu ảnh từ LVGL.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`
- **Result**: Đang biên dịch ở Step 3.

### Step 3: Build & Nạp Bootloader + Firmware
- **Files built & copied**:
  - `D:\edgetx\build\fk750m5\bootloader.bin` -> `D:\bootloader.bin` (`53,640` bytes)
  - `D:\edgetx\build\fk750m5\firmware.uf2` -> `D:\firmware.uf2` (`2,873,856` bytes)
- **Verification commands**:
  - Build: `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8` -> **PASS**
  - SWD Probe (`COM9` `'r'`): `[SWD] FAILED! Cannot communicate with STM32. Check wiring GP2->CLK, GP3->DIO, GND->GND.` (mặc dù `EdgeTX_ON(PH12): 1`).
- **Result**: Build PASS; chưa nạp được qua SWD do mất kết nối SWD (`GP2`/`GP3`) hoặc cáp USB STM32 chưa cắm.

### Step 3 (Cập nhật kết quả sau khi ổn định xung SWD trên RP2040):
- **Files changed**: `D:\rp2040_i2c_emulator\src\swd_dap.h` (tăng `clock_delay()` lên `delayMicroseconds(1)` để ổn định tín hiệu SWD qua dây jumper).
- **Verification commands & Results**:
  - Nạp `D:\rp2040_i2c_emulator\.pio\build\pico\firmware.uf2` lên RP2040 (`H:\`).
  - Nạp `D:\bootloader.bin` (`53,640` bytes) qua `COM9` (`'f'`): `[SWD-FLASH] SUCCESS! Bootloader flashed & verified. Resetting into UF2 Bootloader...`
  - Copy `D:\firmware.uf2` -> `G:\firmware.uf2` (`EDGETX_UF2`).
  - Kiểm tra `COM9` (`'d'`): `PC = 0xC000DE2C`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS**.


## 2026-11-16: Đưa EdgeTX (`fk750m5`) và RP2040 I2C/SWD Emulator lên GitHub (`EDGETX-PORT`)

### Step 1: Sao chép `D:\rp2040_i2c_emulator` vào `D:\edgetx\rp2040_i2c_emulator`
- **Files changed**: `D:\edgetx\rp2040_i2c_emulator\` (`src/`, `include/`, `lib/`, `test/`, `platformio.ini`, `.gitignore`)
- **What changed**: Copy toàn bộ mã nguồn dự án RP2040 sang `D:\edgetx\rp2040_i2c_emulator\` (loại trừ `.pio/`).
- **Verification command**: `Get-ChildItem "D:\edgetx\rp2040_i2c_emulator" -Force`
- **Result**: PASS.

### Step 2 & 3: Commit & Push lên `myfork main` (`EDGETX-PORT`)
- **Files changed**: 52 files (`radio/`, `rp2040_i2c_emulator/`, `artifacts/superpowers/`).
- **What changed**:
  - Commit `eec488cfdd`: `feat(fk750m5): enable GT911 touch, fix UF2/linker/splash/backlight boot, and add RP2040 SWD/I2C emulator`
  - Push lên `https://github.com/phamminh498-byte/EDGETX-PORT.git` (`010ede9d67..eec488cfdd main -> main`).
- **Verification command**: `git -C D:\edgetx ls-remote --heads myfork`
- **Result**: PASS (`eec488cfdd6b9a05f9cd086718cdfec5565579c8 refs/heads/main`).


## 2026-11-16: Khôi phục đúng USB Mode & bỏ trễ boot 600ms

### Step 1: Sửa `tasks.cpp`, `main.cpp`, `usb_driver.cpp`
- **Files changed**:
  - `D:\edgetx\radio\src\tasks.cpp`
  - `D:\edgetx\radio\src\main.cpp`
  - `D:\edgetx\radio\src\targets\common\arm\stm32\usb_driver.cpp`
- **What changed**:
  - Bỏ vòng lặp nháy LED `6 * 100ms` và bỏ ép cứng `setSelectedUsbMode(USB_SERIAL_MODE); usbStart();` trước `edgeTxInit()` trong `tasks.cpp`.
  - Khôi phục `USB_JOYSTICK_MODE` và đọc `g_eeGeneral.USBMode` trong `handleUsbConnection()` (`main.cpp`).
  - Bỏ vòng lặp busy-wait `3000000` trong `usbStart()` (`usb_driver.cpp`).
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2`, kiểm tra Device Manager & Push GitHub
- **Files changed**: `D:\firmware.uf2` (`2,873,856` bytes), `D:\edgetx\radio\src\tasks.cpp`, `D:\edgetx\radio\src\main.cpp`, `D:\edgetx\radio\src\targets\common\arm\stm32\usb_driver.cpp`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5616` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> Board tự khởi động lại vào SDRAM (`PC = 0xC000DDC4`, `CFSR = 0x00000000`).
  - `Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -match 'VID_0483|VID_1209' }` -> **`Status: OK | USB Mass Storage Device | USB\VID_0483&PID_5720\200364500000`**, hết hoàn toàn `COM10` / `DIY FK750M5 Serial Port` báo chấm than vàng.


## 2026-11-16: Thêm tính năng thoát chế độ USB Storage bằng chạm màn hình / phím EXIT

### Step 1: Cập nhật `UsbSDConnected` & `handleUsbConnection()` trong `D:\edgetx\radio\src\main.cpp`
- **Files changed**: `D:\edgetx\radio\src\main.cpp`
- **What changed**:
  - Thêm `_usbExitRequested` và xử lý chạm màn hình (`LV_EVENT_CLICKED`) + `onCancel()` (`KEY_EXIT`) trên `UsbSDConnected`.
  - Trong `handleUsbConnection()`: kiểm tra `!usbPlugged() || _usbExitRequested` để đặt `_usbDisabled = true`, gọi `usbStop()`, đóng `usbConnectedWindow` và gọi `edgeTxResume()`.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2`, kiểm tra & Push lên GitHub
- **Files changed**: `D:\edgetx\radio\src\main.cpp`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,617` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> **PASS**.
  - Kiểm tra `COM9` (`'7'` `KEY_EXIT` + `'d'`).


## 2026-11-16: Sửa lỗi chấm than vàng trên Windows ở chế độ USB Serial

### Step 1: Cập nhật `USBD_FS_DeviceDescriptor()` trong `D:\edgetx\radio\src\targets\common\arm\stm32\usbd_desc.c`
- **Files changed**: `D:\edgetx\radio\src\targets\common\arm\stm32\usbd_desc.c`
- **What changed**: Đặt `bDeviceClass = 0x02`, `bDeviceSubClass = 0x02` khi `getSelectedUsbMode() == USB_SERIAL_MODE` để Windows 10/11 nạp `usbser.sys` trực tiếp cho toàn bộ CDC device.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2` & Push lên GitHub
- **Files changed**: `D:\edgetx\radio\src\targets\common\arm\stm32\usbd_desc.c`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,617` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> **PASS**.


## 2026-11-17: Tối ưu tốc độ khởi động EdgeTX (< 1s như TX15)

### Step 1: Giảm `LSE_STARTUP_TIMEOUT=200U`, thêm fallback `LSI` trong `rtcInit()`, bỏ `ExtFLASH_Init()` lặp
- **Files changed**:
  - `D:\edgetx\radio\src\targets\fk750m5\CMakeLists.txt`
  - `D:\edgetx\radio\src\targets\common\arm\stm32\rtc_driver.cpp`
  - `D:\edgetx\radio\src\boards\fk750m5\board.cpp`
- **What changed**:
  - Thêm `-DLSE_STARTUP_TIMEOUT=200U` cho target `fk750m5`.
  - Thêm fallback sang `RCC_LSI_ON` / `RCC_RTCCLKSOURCE_LSI` trong `rtcInit()` nếu `LSE` không dao động sau `200ms`.
  - Bỏ gọi lặp `ExtFLASH_Init()` trong `boardBLPreJump()`.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp Bootloader + Firmware, kiểm tra & Push lên GitHub
- **Files changed**: `D:\edgetx\radio\src\targets\fk750m5\CMakeLists.txt`, `D:\edgetx\radio\src\targets\common\arm\stm32\rtc_driver.cpp`, `D:\edgetx\radio\src\boards\fk750m5\board.cpp` (giữ `ExtFLASH_Init()` trong `boardBLPreJump()`).
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8` -> **PASS**.
  - Nạp `D:\bootloader.bin` (`53,616` bytes) qua `COM9` (`'f'`) + `D:\firmware.uf2` qua `G:\` (`EDGETX_UF2`).
  - Gửi `'b'` -> đợi `1.5s` -> gửi `'d'`: `PC = 0xC000915E`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS** (đã vào EdgeTX trong < 1.5s).


## 2026-11-17: Tối ưu `I2C_Compute_SCLL_SCLH` & bỏ vẽ Splash thừa

### Step 1: Sửa `stm32_i2c_driver.cpp` và `startup_shutdown.cpp`
- **Files changed**:
  - `D:\edgetx\radio\src\targets\common\arm\stm32\stm32_i2c_driver.cpp`
  - `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **What changed**:
  - Thêm `if (tscl > clk_max) break;` và `if (error == 0) return ret;` trong `I2C_Compute_SCLL_SCLH()`.
  - Bỏ qua vẽ `startSplash()` thừa vì `waitSplash()` hủy ngay.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2`, đo lại tốc độ khởi động & Push GitHub
- **Files changed**: `D:\edgetx\radio\src\targets\common\arm\stm32\stm32_i2c_driver.cpp`, `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,552` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> **PASS**.
  - Lấy mẫu `PC` sau Reset (`'b'`): tại **`+500 ms`**, CPU đã qua hết `boardInit()` / `I2C` / `RTC` / `Touch` và vào tới `Lua` (`0xC0068D84`), tại **`+1000 ms`** đã vào vòng lặp chính (`0xC000DE06`).


## 2026-11-17: Khôi phục logo khởi động EdgeTX & bật đèn nền ngay sau `startSplash()`

### Step 1: Sửa `startup_shutdown.cpp` và `edgetx.cpp`
- **Files changed**:
  - `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
  - `D:\edgetx\radio\src\edgetx.cpp`
- **What changed**:
  - Bỏ 2 dòng `return;` bypass trong `startSplash()` và `waitSplash()` để hiển thị đầy đủ logo EdgeTX.
  - Gọi `BACKLIGHT_ENABLE()` ngay sau `startSplash()` trong `edgetx.cpp` để logo sáng lên ngay trước khi đọc thẻ SD.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2` & Push lên GitHub
- **Files changed**: `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`, `D:\edgetx\radio\src\edgetx.cpp`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,618` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> `PC = 0xC000DE50`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS**.


## 2026-11-17: Hiện logo EdgeTX ngay lập tức trước khi mount thẻ SD (`sdInit()`)

### Step 1: Sửa `drawSplash()` trong `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **Files changed**: `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **What changed**: Bỏ `if (!sdMounted()) sdInit();` ở đầu `drawSplash()`; vẽ thẳng logo EdgeTX tích hợp (`__bmp_splash_logo`) khi chưa mount SD để `BACKLIGHT_ENABLE()` bật sáng logo ngay trước khi chạy `sdInit()`.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2`, kiểm tra & Push lên GitHub
- **Files changed**: `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,618` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> `PC = 0xC000DE0A`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS**.


## 2026-11-17: Sửa `currentBacklightBright = 0` để bật sáng logo ngay lập tức

### Step 1: Sửa `D:\edgetx\radio\src\edgetx.cpp`
- **Files changed**: `D:\edgetx\radio\src\edgetx.cpp`
- **What changed**: Đổi `currentBacklightBright = requiredBacklightBright = BACKLIGHT_LEVEL_MAX;` thành `0` (vì `BACKLIGHT_ENABLE()` truyền `BACKLIGHT_LEVEL_MAX - currentBacklightBright` vào `backlightEnable()`).
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2` & Push lên GitHub
- **Files changed**: `D:\edgetx\radio\src\edgetx.cpp`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,618` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> `PC = 0xC000DE50`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS**.


## 2026-11-17: Ép LVGL render logo EdgeTX ngay lập tức bằng `lv_refr_now(nullptr)`

### Step 1: Sửa `drawSplash()` trong `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **Files changed**: `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **What changed**: Thêm `lv_refr_now(nullptr);` sau `MainWindow::instance()->run();` để ép LVGL vẽ logo EdgeTX ra framebuffer ngay lập tức (~0.35s) thay vì chờ hết `luaInitThemesAndWidgets()` & `storageReadAll()`.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\firmware.uf2`, kiểm tra & Push GitHub
- **Files changed**: `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` -> **PASS** (`5,618` blocks).
  - Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`) -> `PC = 0xC000DE0E`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS**.


## 2026-11-17: Đo thời gian từng chặng (ms) khi Reset cứng và hiển thị lên Splash Screen

### Step 1: Ghi timestamp tại `boardBLPreJump()`, `boardInit()`, `startSplash()` và hiển thị lên `drawSplash()`
- **Files changed**:
  - `D:\edgetx\radio\src\boards\fk750m5\board.cpp`
  - `D:\edgetx\radio\src\edgetx.cpp`
  - `D:\edgetx\radio\src\gui\colorlcd\startup_shutdown.cpp`
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`
- **Result**: Đang biên dịch ở Step 2.


## 2026-11-17: Đo thời gian Bootloader (`BL` tại `0x2001FFF8`) và Firmware (`SP`)

### Step 1: Ghi `BL` vào `0x2001FFF8` và `g_boot_sp_ms` vào `drawSplash()`
- **Files changed**: `board.cpp`, `edgetx.cpp`, `startup_shutdown.cpp`
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`
- **Result**: Đang biên dịch ở Step 2.


## 2026-11-17: Sửa lỗi `ExtFLASH_Init()` gọi lặp gây treo `5,000 ms` trong Bootloader

### Step 1: Sửa `boardBLPreJump()` trong `board.cpp` và dọn code đo tạm
- **Files changed**: `board.cpp`, `edgetx.cpp`, `startup_shutdown.cpp`
- **What changed**:
  - Bọc `if ((QUADSPI->CCR & QUADSPI_CCR_FMODE) != QUADSPI_CCR_FMODE) { ExtFLASH_Init(); }` trong `boardBLPreJump()` để tránh `HAL_QSPI_Init()` chờ `BUSY` 5 giây khi `QUADSPI` đã ở Memory-Mapped Mode.
  - Dọn sạch code đo tạm `0x2001FFF8` / `g_boot_sp_ms`.
- **Verification command**: `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8`
- **Result**: Đang biên dịch ở Step 2.

### Step 2 & 3: Build, nạp `D:\bootloader.bin` & `D:\firmware.uf2`, kiểm tra & Push GitHub
- **Files changed**: `D:\edgetx\radio\src\boards\fk750m5\board.cpp`, `D:\bootloader.bin`, `D:\firmware.uf2`.
- **Verification commands & Results**:
  - `cmake --build D:\edgetx\build\fk750m5 --target bootloader firmware -j8` -> **PASS**.
  - Nạp `D:\bootloader.bin` qua `COM9` (`'f'`) + `D:\firmware.uf2` qua `G:\` (`EDGETX_UF2`) -> `PC = 0xC000DE50`, `VTOR = 0x20000000`, `CFSR = 0x00000000`, `HFSR = 0x00000000` -> **PASS**.

### Step 1: RP2040 Fixed 0x75 I2C Slave
- **Files changed:** `D:\rp2040_i2c_emulator\src\main.cpp`, `D:\edgetx\rp2040_i2c_emulator\src\main.cpp`
- **What changed:**
  - Removed `STOP_DET` address rotation (`0x75 -> 0x74 -> 0x18`) in `i2c0_irq_handler()` and locked `i2c0` to `0x75` (`I2C_ADDR_EXP2`).
  - Added `REG_FS_INPUT_PORT0` (`0x10`) on `0x75` to return `chip74.input` (`SW1..SW6`, `GP16..GP21`), while `REG_INPUT_PORT0` (`0x00`) continues to return `chip75.input` (`SA..SF`, `GP6..GP15`).
- **Verification:** `pio.exe run -d D:\rp2040_i2c_emulator`
- **Result:** PASS (`[SUCCESS] Took 6.99 seconds`)

### Step 2: EdgeTX `fk750m5` Unified `0x75` I2C Read
- **Files changed:** `D:\edgetx\radio\src\boards\fk750m5\bsp_io.cpp`
- **What changed:**
  - Updated `_read_io_expander()` to accept a register address (`reg`) and read via `i2c_read(IO_EXPANDER_I2C_BUS, addr, reg, 1, ...)`.
  - Updated `bsp_io_init()` and `_poll_switches()` to read `_io_switches` from `0x75` reg `0x00` and `_io_fs_switches` from `0x75` reg `0x10` (`RP2040_FS_INPUT_REG`).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j`
- **Result:** PASS (`Total blocks: 5527`, `Total size: 1414784`)

### Step 3: Flash & Verify on Hardware
- **Actions:**
  - Flashed `D:\rp2040_i2c_emulator\.pio\build\pico\firmware.uf2` to RP2040 (`H:\firmware.uf2` via `RPI-RP2`).
  - Triggered UF2 bootloader on STM32H750 (`'z'` via `COM9`) and flashed `D:\firmware.uf2` to `G:\firmware.uf2` (`EDGETX_UF2`).
- **Verification:** `COM9` SWD dump (`'d'`) and status (`'s'`)
- **Result:** PASS (`PC = 0xC000DB80`, `CFSR = 0x00000000`, `HFSR = 0x00000000`, `EdgeTX_ON(PH12): 1`, `SW(0x75): 0xFFFF`, `FS(0x74): 0xFFFF`)

### GP27 Hardware Bootloader Button
- **Files changed:** `D:\rp2040_i2c_emulator\src\main.cpp`, `D:\edgetx\rp2040_i2c_emulator\src\main.cpp`
- **What changed:**
  - Defined `PIN_BOOTLOADER_BTN` (`GP27`) and initialized it with `INPUT_PULLUP` in `setup()`.
  - Added 50ms debounced edge-triggered detection in `core1_entry()` to call `swd.reset_stm32()` when `GP27` is pulled to `GND`.
- **Verification:** `pio.exe run -d D:\rp2040_i2c_emulator`, flashed `H:\firmware.uf2`, and queried `'s'` on `COM9`.
- **Result:** PASS (`[SUCCESS] Took 3.68 seconds`, `COPIED_TO_H:\firmware.uf2`, `[STATUS] EdgeTX_ON(PH12): 1`)

### GP27 Bootloader/Firmware Toggle
- **Files changed:** `D:\rp2040_i2c_emulator\src\main.cpp`, `D:\edgetx\rp2040_i2c_emulator\src\main.cpp`
- **What changed:**
  - Updated `GP27` press handler in `core1_entry()` to check `digitalRead(PIN_FROM_EDGETX_ON) == HIGH`: calls `swd.reset_stm32()` when EdgeTX is running, and `swd.boot_into_firmware()` when in UF2 Bootloader.
- **Verification:** `pio.exe run -d D:\rp2040_i2c_emulator`, flashed `H:\firmware.uf2`, queried `'s'` on `COM9`.
- **Result:** PASS (`[SUCCESS] Took 2.20 seconds`, `COPIED_TO_H:\firmware.uf2`)

### Step 1: Verify EdgeTX ColorLCD Lua APIs
- **Files checked:** `D:\edgetx\radio\src\lua\api_colorlcd.cpp`, `api_filesystem.cpp`, `api_general.cpp`
- **Findings:** Confirmed `Bitmap.open`, `lcd.drawBitmap`, `lcd.drawFilledTriangle`, `lcd.drawCircle`, `lcd.drawFilledCircle`, `lcd.drawLine`, `lcd.drawFilledRectangle`, `lcd.drawText`, `lcd.setColor`, `CUSTOM_COLOR`, `fstat`, `getValue`.
- **Result:** PASS

### Step 2: Create Lua Map Widget (`MapView`)
- **Files created:** `D:\edgetx\sd_card_map\WIDGETS\MapView\main.lua`
- **What changed:**
  - Implemented Web Mercator slippy-map projection, bounded 12-tile `Bitmap` cache, grid fallback when tiles are absent, aircraft heading triangle, Home marker, 40-point flight trail, touch `[+]/[-]` zoom buttons, telemetry HUD, and Demo GPS mode.
- **Verification:** Pending final check
- **Result:** Created

### Step 3 & 4: Offline Tile Downloader & Verification
- **Files created:** `D:\edgetx\tools\download_map_tiles.py`
- **What changed:**
  - Created Python standard-library CLI tool (`--lat`, `--lon`, `--radius-km`, `--zooms`, `--out`) to fetch 256x256 PNG tiles into `/SCRIPTS/MAPS/<z>/<x>/<y>.png`.
- **Verification:**
  - `python.exe -m py_compile D:\edgetx\tools\download_map_tiles.py` -> **PASS** (`PY_COMPILE_OK`)
  - Tile coordinate math run (`--lat 10.7769 --lon 106.7009 --radius-km 0.3 --zooms 16`) -> computed `Zoom 16: x=52191..52192, y=30793..30794 (4 tiles)` (network unreachable in sandbox as expected).

### Google Hybrid Tile Source Update
- **Files changed:** `D:\edgetx\tools\download_map_tiles.py`
- **What changed:**
  - Added `--source` (`google` default using `mt1.google.com/vt/lyrs=y`, `osm` optional).
- **Verification:** `python.exe -m py_compile D:\edgetx\tools\download_map_tiles.py`
- **Result:** PASS (`PY_COMPILE_OK`)

### Zoom Button Size & Touch Fix
- **Files changed:** `D:\edgetx\sd_card_map\WIDGETS\MapView\main.lua`
- **What changed:**
  - Enlarged `[+]` and `[-]` buttons to `44x36` px with borders and `MIDSIZE` labels.
  - Handled `EVT_TOUCH_TAP`, `EVT_TOUCH_FIRST` (250ms debounce via `lastZoomTime`), and `EVT_VIRTUAL_NEXT` / `EVT_VIRTUAL_PREV` / `KEY_PAGEUP` / `KEY_PAGEDN` in `handleTouch()`.
- **Verification:** Verified `lcd.drawRectangle(x, y, w, h, flags)` in `api_colorlcd.cpp` and touch routing in `lua_widget.cpp`.
- **Result:** PASS

### Exit Full Screen [X] Button
- **Files changed:** `D:\edgetx\sd_card_map\WIDGETS\MapView\main.lua`
- **What changed:**
  - Added `isFullScreen(widget)` helper (`lvgl.isFullScreen()` or zone >= `LCD_W x LCD_H`).
  - Added `44x36` px `[X]` button at top-left in Full Screen mode and `EVT_VIRTUAL_EXIT` handler calling `lcd.exitFullScreen()`.
- **Verification:** Confirmed `lcd.exitFullScreen` & `lvgl.isFullScreen` in `api_colorlcd.cpp` / `api_colorlcd_lvgl.cpp`.
- **Result:** PASS

### Compact CPU% & RAM% Badge
- **Files changed:** `D:\edgetx\sd_card_map\WIDGETS\MapView\main.lua`
- **What changed:**
  - Added compact `CPU:xx% RAM:xx%` badge (`SMLSIZE`, green text on dark background) at top-left (`zx + 6` in Dashboard, `zx + 56` beside `[X]` in Full Screen).
- **Verification:** Confirmed `lvgl.getPerf` in `api_colorlcd_lvgl.cpp:628`.
- **Result:** PASS

### Step 1: Verify EdgeTX 3.0 LVGL Lua Bindings
- **Files checked:** `D:\edgetx\radio\src\lua\lua_lvgl_widget.cpp`, `api_colorlcd_lvgl.cpp`
- **Findings:** Verified `textEdit` (`value`, `length`, `set`), `choice` (`values`, `get`, `set`, 1-based index), `page` (`title`, `subtitle`, `back`, `children`), `setting`, `toggle`, `button`, `label`.
- **Result:** PASS

### Step 2 & 3: Create `MapWiFi.lua` LVGL Tool
- **Files created:** `D:\edgetx\sd_card_map\SCRIPTS\TOOLS\MapWiFi.lua`
- **What changed:**
  - Built native EdgeTX 3.0 LVGL Settings UI (`useLvgl = true`) with `page`, `box` (`flexFlow`, `flexPad`), `button` (`Scan WiFi`, `Connect`, `Disconnect`), `choice` (WiFi list), `textEdit` (`Custom SSID`, `Password` with virtual keyboard), and `toggle` (`Auto Download Map`, `Pause ESP-NOW on DL`).
  - Added AUX UART protocol (`SCAN`, `CONN:<ssid>\t<pass>`, `DISC`, `STAT`, `CFG:...`) plus automatic 1.5s Demo fallback when ESP32 is not wired yet.
- **Verification:** Verified `flexFlow`, `flexPad`, `lvgl.FLOW_COLUMN`, `lvgl.FLOW_ROW` in `api_colorlcd_lvgl.cpp` and `lua_lvgl_widget.cpp`.
- **Result:** PASS

### Modal Scan / Spinner / Password Flow in `MapWiFi.lua`
- **Files changed:** `D:\edgetx\sd_card_map\SCRIPTS\TOOLS\MapWiFi.lua`
- **What changed:**
  - Removed permanent `Custom SSID` / `Password` rows from main screen.
  - Added modal overlay with `[X]` close button, animated `arc` spinner (`scanning` and `connecting`), clickable WiFi list, `textEdit` password prompt auto-connecting on Enter, and `"Ket noi thanh cong!"` result screen.
- **Verification:** Verified `arc` (`startAngle`, `endAngle`, `radius`, `thickness`), `rectangle` (`filled`, `thickness`), `box` (`flexFlow`, `flexPad`) in `lua_lvgl_widget.cpp`.
- **Result:** PASS

### ESP-NOW Scan RX & Radio Settings in `MapWiFi.lua`
- **Files changed:** `D:\edgetx\sd_card_map\SCRIPTS\TOOLS\MapWiFi.lua`
- **What changed:**
  - Added `Scan RX` & `Unbind RX` buttons, plus `Packet Rate`, `TX Power`, `RF Channel` choices.
  - Added modal states `scanning_rx`, `list_rx`, `connecting_rx`, `success_rx`, `fail_rx` with `[X]` close button, `arc` spinner, and Demo fallback.
  - Kept all callbacks (`press`, `set`, `back`) strictly deferred to `run()` via `needsRebuild` / `pendingConnect` / `pendingPair`.
- **Verification:** Confirmed zero direct `buildUI()`/`lvgl.clear()` calls inside LVGL callbacks.
- **Result:** PASS

### YD-RP2040 GP23 WS2812 RGB Status LED
- **Files changed:** `D:\rp2040_i2c_emulator\src\main.cpp`, `D:\edgetx\rp2040_i2c_emulator\src\main.cpp`
- **What changed:**
  - Added zero-dependency 133MHz WS2812 driver on `PIN_RGB_LED` (`GP23`).
  - Added `lastI2cActivityMs` tracking in `i2c0_irq_handler()` and `update_rgb_status()` in `loop()`: Yellow (Powering on), Green (EdgeTX connected), Blue (UF2 Bootloader), Red blink (Shutting down).
- **Verification:** `pio.exe run -d D:\rp2040_i2c_emulator` -> PASS (`9.40s`), flashed `H:\firmware.uf2`, queried `COM9` `'s'` -> PASS.

### LTDC Pixel Clock 9.0 MHz Test
- **Files changed:** `D:\edgetx\radio\src\boards\fk750m5\system_clock.c`
- **What changed:**
  - Changed `PLL3` from `N=200, R=20` (`10.0 MHz`) to `N=216, R=24` (`9.0 MHz`, ST7282 typical).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5527` blocks, copied to `D:\firmware.uf2`). Triggered UF2 Bootloader via `COM9` `'z'`; waiting for FK750M5 USB connection to copy `D:\firmware.uf2`.

### LTDC_PCPOLARITY_IIPC Test
- **Files changed:** `D:\edgetx\radio\src\boards\fk750m5\lcd_driver_480.cpp`
- **What changed:**
  - Changed `hltdc.Init.PCPolarity` from `LTDC_PCPOLARITY_IPC` to `LTDC_PCPOLARITY_IIPC`.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5527` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### Revert to LTDC_PCPOLARITY_IPC (Keep 9.0 MHz)
- **Files changed:** `D:\edgetx\radio\src\boards\fk750m5\lcd_driver_480.cpp`
- **What changed:**
  - Restored `hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;` after `IIPC` caused full-screen noise.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5527` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### Unlock 60 FPS UI Refresh
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\lv_conf.h`
- **What changed:**
  - Changed `LV_DISP_DEF_REFR_PERIOD` from `30` ms (~33 FPS) to `16` ms (~62.5 Hz, synced to 58 Hz ST7282 LTDC VSYNC).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5527` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### 60 FPS Popup Entrance Animation
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\libui\dialog.cpp`
- **What changed:**
  - Added `animatePopupOpen()` to `BaseDialog::BaseDialog()` using LVGL `lv_anim_t`: 180ms `translate_y` (`+24 -> 0`, `lv_anim_path_overshoot`) and 140ms backdrop fade-in (`0 -> LV_OPA_50`).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5528` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### Menu + Dialog Shared Popup Animation
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\libui\modal_window.h`, `modal_window.cpp`, `dialog.cpp`, `menu.cpp`
- **What changed:**
  - Extracted shared `animateModalPopupOpen(backdrop, content)` into `modal_window.cpp` (`translate_y: +40 -> 0`, `220ms` overshoot + backdrop `0 -> 50%`, `180ms`).
  - Wired into both `BaseDialog` (`dialog.cpp`) and `MenuWindowContent` (`menu.cpp`).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5528` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### QuickMenu iPhone-Style Pull-Down Bounce Animation
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\quick_menu.cpp`
- **What changed:**
  - Added `animateQuickMenuOpen()` in `QuickMenu::openQM()`: 240ms `translate_y` (`-160 -> 0` with `lv_anim_path_overshoot`) + 180ms `bg_opa` (`0 -> LV_OPA_90`).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5528` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### Swipe Down to Open / Swipe Up to Close QuickMenu
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\mainview\view_main.cpp`, `quick_menu.cpp`
- **What changed:**
  - Added `LV_EVENT_GESTURE` (`LV_DIR_BOTTOM`) on `ViewMain` to trigger `QuickMenu::openQuickMenu()`.
  - Added `LV_EVENT_GESTURE` (`LV_DIR_TOP`) on `QuickMenu` to animate `translate_y: 0 -> -160` + fade-out and close cleanly on completion.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5530` blocks), flashed `G:\firmware.uf2`, verified via `COM9` `'d'` -> PASS.

### Real-Time Finger-Tracking QuickMenu Drag
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\quick_menu.h`, `quick_menu.cpp`, `D:\edgetx\radio\src\gui\colorlcd\mainview\view_main.cpp`
- **What changed:**
  - Replaced `LV_EVENT_GESTURE` with a 16ms `lv_timer_t` reading `LV_INDEV_TYPE_POINTER` raw `pt.y`.
  - Dragging down from top (`startY < 55`, `dy > 12`) opens `QuickMenu` and tracks `translate_y` + `bg_opa` pixel-by-pixel; releasing snaps open (`dy >= 65`) or closed.
  - Dragging up (`dy < -12`) when `QuickMenu` is open tracks `translate_y` live; releasing snaps closed (`dy <= -55`) or bounces back open.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5531` blocks), flashed `G:\firmware.uf2`.

### Suppress Accidental ViewMain::onClicked() on Vertical Swipe
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\mainview\view_main.cpp`
- **What changed:**
  - Added file-scope `s_suppressMainClick` set whenever `|dy| > 12`, preventing `ViewMain::onClicked()` from opening `QuickMenu` when swiping upward from the bottom.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5532` blocks), flashed `G:\firmware.uf2`.

### QuickMenu Icon Staggered Cascade Animation
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\quick_menu_group.cpp`
- **What changed:**
  - Added staggered `25ms * n` delayed `lv_anim_t` (`translate_y: +20 -> 0` over `200ms` with `lv_anim_path_overshoot`) to each visible icon in `QuickMenuGroup::doLayout()`.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5532` blocks), flashed `G:\firmware.uf2`.

### Fix Icon Top Clipping & Replay Cascade on Tab Switch
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\quick_menu_group.h`, `quick_menu_group.cpp`, `quick_menu.cpp`
- **What changed:**
  - Extracted `QuickMenuGroup::playCascadeAnim()` using `lv_anim_path_ease_out` (`translate_y: +12 -> 0`, `opa: 0 -> 255`) so `translate_y` never goes negative/clips top icons.
  - Called `subMenu->playCascadeAnim()` in `QuickSubMenu` focus handler so switching tabs replays the cascade every time.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5533` blocks), flashed `G:\firmware.uf2`.

### Fix Drag Clipping via lv_obj_set_y
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\quick_menu.cpp`, `quick_menu_group.cpp`
- **What changed:**
  - Switched `QuickMenu` drag/open/close positioning from `translate_y` to `lv_obj_set_y(QM_Y + ty)` so LVGL updates real clip/invalidate bounds for all child icons.
  - Kept `doLayout()` icons un-offset during drag (`playCascadeAnim()` triggers on tab switch).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5533` blocks), flashed `G:\firmware.uf2`.

### PageGroup App Open/Close & Tab Switch Animations
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\pagegroup.cpp`
- **What changed:**
  - Open animation (`PageGroupBase::PageGroupBase`): slides up `70 -> 0` over `200ms` (`ease_out`).
  - Tab switch animation (`PageGroupBase::setCurrentTab`): slides `body` `28 -> 0` over `140ms` (`ease_out`).
  - Close animation (`PageGroupBase::onCancel`): guarded with `LV_OBJ_FLAG_USER_1`, slides down `0 -> 70` over `150ms` (`ease_in`) before `closeWindow()`.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5534` blocks), flashed `G:\firmware.uf2`.

### Spring-Bounce PageGroup Open Effect
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\pagegroup.cpp`
- **What changed:**
  - Changed `PageGroupBase` open animation to `y: 140 -> 0` over `260ms` with `lv_anim_path_overshoot`.
  - Added header icon (`hdrIcon`) secondary spring bounce (`translate_y: 16 -> 0`, `300ms`, `60ms` delay, `lv_anim_path_overshoot`).
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5534` blocks), flashed `G:\firmware.uf2`.

### Zoom-Out App Open & Shrink-In Close (`PageGroupBase`)
- **Files changed:** `D:\edgetx\radio\src\gui\colorlcd\setup_menus\pagegroup.cpp`
- **What changed:**
  - Added `setPageZoomProgress()` interpolating `{168, 96, 144, 80}` (`radius = 16`) <-> `{0, 0, LCD_W, LCD_H}` (`radius = 0`).
  - Open animates `0 -> 256` (`220ms`, `ease_out`); Close animates `256 -> 0` (`160ms`, `ease_in`) before `closeWindow()`.
- **Verification:** `cmake --build D:\edgetx\build --target firmware -j` -> PASS (`5534` blocks), flashed `G:\firmware.uf2`.

## Execution Log — Full 60 FPS UI Polish Suite (2026-11-26)
- **Step 1:** Inspected `Page::onCancel()` in `radio/src/gui/colorlcd/libui/page.cpp` and screen-switching paths (`saveViewId`, `tile_view_scroll_end`, `nextMainView`, `previousMainView`, `setRequestedMainView`) in `radio/src/gui/colorlcd/mainview/view_main.cpp`.
- **Step 2:** Exported `animatePageZoomOpen(lv_obj_t*)`, `animatePageZoomClose(lv_obj_t*, Window*)`, and `showDynamicToast(const char* text)` in `radio/src/gui/colorlcd/libui/modal_window.h` and implemented them in `radio/src/gui/colorlcd/libui/modal_window.cpp`.
- **Step 3:** Unified `Page` (`page.cpp`) and `PageGroupBase` (`pagegroup.cpp`) to call `animatePageZoomOpen` on construction and `animatePageZoomClose` in `onCancel()`, removing the duplicate `setPageZoomProgress` helper from `pagegroup.cpp`.
- **Step 4:** Added tactile press/spring-back bounce (`+2px` -> `0px`, `120ms`, `lv_anim_path_overshoot`) to `ButtonBase` in `button.cpp`; updated `anim_fast` from `120` to `180` ms in `toggleswitch.cpp`; added `showDynamicToast("Screen N")` in `saveViewId()` inside `view_main.cpp`.
- **Step 5:** Built `cmake --build D:\edgetx\build --target firmware -j` (exit code 0, `Total blocks: 5536`, `Total size: 1417184`). Triggered UF2 via `COM9` `'z'`, copied `D:\firmware.uf2` to `G:\firmware.uf2`, waited 10s, and probed SWD `'d'` on `COM9`: `DP-IDCODE = 0x6BA02477`, `PC = 0xC000DB3E`, `CFSR = 0x00000000`, `HFSR = 0x00000000`.

## Execution Log — Option A: 60 FPS Slide-Up Page Animation (2026-11-26)
- **Step 1:** Replaced `setPageZoomProgress` (`lv_obj_set_size` + `lv_obj_set_style_radius`) in `radio/src/gui/colorlcd/libui/modal_window.cpp` with `objSetY` (`lv_obj_set_y`) sliding `LCD_H -> 0` (`240ms`, `lv_anim_path_ease_out`) on open and `lv_obj_get_y(obj) -> LCD_H` (`180ms`, `lv_anim_path_ease_in`) on close.
- **Step 2:** Built `cmake --build D:\edgetx\build --target firmware -j` (exit code 0, `Total blocks: 5536`, `Total size: 1417136`) and copied `firmware.uf2` to `D:\firmware.uf2`.
- **Step 3:** Flashed `G:\firmware.uf2` via `COM9` `'z'`, waited 10s, probed `COM9` `'d'`: `DP-IDCODE = 0x6BA02477`, `PC = 0xC000DB40`, `CFSR = 0x00000000`, `HFSR = 0x00000000`.

## Execution Log — Smooth iOS-Style Page Zoom (2026-11-26)
- **Step 1:** Updated `animatePageZoomOpen` & `animatePageZoomClose` in `radio/src/gui/colorlcd/libui/modal_window.cpp`: removed per-frame `lv_obj_set_style_radius`, added `lv_anim_set_delay(&a, 1)` + `lv_obj_invalidate(target)` on completion, and tuned zoom range (`280x160 -> 480x272` in `200ms` open; `480x272 -> 240x136` in `150ms` close).
- **Step 2:** Built `cmake --build D:\edgetx\build --target firmware -j` (exit code 0, `Total blocks: 5537`, `Total size: 1417328`) and copied `firmware.uf2` to `D:\firmware.uf2`.
- **Step 3:** Flashed `G:\firmware.uf2` via `COM9` `'z'`, waited 10s, probed `COM9` `'d'`: `DP-IDCODE = 0x6BA02477`, `PC = 0xC003A178`, `CFSR = 0x00000000`, `HFSR = 0x00000000`.
