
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
