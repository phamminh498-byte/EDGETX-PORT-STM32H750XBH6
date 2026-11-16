# Superpowers Review: EdgeTX FK750M5-XBH6 Port & Diagnostic Changes

## Scope of Review
- EdgeTX FK750M5-XBH6 (STM32H750XBH6, 8MB QSPI, 32MB SDRAM Bank 1, LTDC 480x272)
- Target changes: `radio/src/boards/fk750m5`, `radio/src/targets/fk750m5`, `radio/src/tasks.cpp`, `radio/src/edgetx.cpp`, `radio/src/targets/common/arm/stm32/`
- Auxiliary standalone test harness: `D:\lcd_test_fk750`

---

## 1. Blockers
*(None that prevent immediate hardware testing; existing firmware compiles clean)*

---

## 2. Majors

### M1. Double invocation and race condition in `usbStart()`
- **Locations**: `radio/src/tasks.cpp:193` and `radio/src/tasks.cpp:73`
- **Issue**: `tasksStart()` calls `usbStart()` before starting the FreeRTOS scheduler (`RTOS_START()`). Then `menusTask()` immediately calls `usbStart()` again.
- **Impact**: In STM32 USB Device stack, calling `USBD_Init()` or `USBD_Start()` back-to-back without de-init or while interrupt endpoints are partially configured can corrupt `pClassData` and lock the USB peripheral state machine.
- **Fix**: Remove the premature `usbStart()` call from `tasksStart()` before RTOS scheduler starts, or guard it with `if (!usbStarted())`.

### M2. Hardcoded bypass of board power-off and keys
- **Locations**: `radio/src/boards/fk750m5/board.cpp:250`, `radio/src/boards/fk750m5/bsp_io.cpp:154, 161`, `radio/src/targets/common/arm/stm32/pwr_driver.cpp:123`
- **Issue**:
  - `boardOff()` contains `return; // Prevent shutdown when testing!`
  - `pwrPressed()` returns `false` unconditionally whenever `usbPlugged()` is true.
  - `bsp_io_init()` comments out return `-1` on PCA95xx I2C init failure.
- **Impact**: While necessary for bare-board bench debugging without power buttons/gimbals attached, leaving these in production will prevent normal power-off and battery discharge safety.

### M3. Disabled LTDC display flush and display enable in EdgeTX
- **Location**: `radio/src/boards/fk750m5/lcd_driver_480.cpp:508`
- **Issue**: `lcdInit()` has an early return:
  ```cpp
  lcdSetFlushCb(nullptr);
  return;
  __HAL_LTDC_ENABLE(&hltdc);
  ```
- **Impact**: When the user receives the physical LCD and plugs it into EdgeTX, the screen will remain dark until this early return is removed and `__HAL_LTDC_ENABLE` is executed.

---

## 3. Minors

### m1. Diagnostic busy-wait loops in `main.c` / `edgetx.cpp` / `board.cpp`
- **Locations**: `radio/src/edgetx.cpp:1797, 1827, 1835, 1854`, `radio/src/boards/fk750m5/board.cpp:125, 241`
- **Issue**: Multiple `for (volatile int t=0; t<...; t++)` delay loops are present for diagnostic blink sequences.
- **Impact**: Increases boot time by ~3-4 seconds. Once hardware setup is validated, these should be placed under `#if defined(DEBUG_BOOT_LEDS)` or cleaned up.

### m2. Temporary hardcoded UF2 bootloader jump condition
- **Location**: `radio/src/boards/fk750m5/board.cpp:119`
- **Issue**: `boardBLStartCondition()` currently returns `true` (forces UF2 disk mount). When ready to boot EdgeTX automatically on power-up, it needs to return `false` (or check physical buttons like `BOOTLOADER_KEYS`).

---

## 4. Nits

### n1. Unused static function warning
- **Location**: `radio/src/boards/fk750m5/board.cpp:82`
- **Issue**: `warning: 'void gyroInit()' defined but not used [-Wunused-function]`.
- **Fix**: Wrap with `#if defined(USE_GYRO)` or remove if gyro is unpopulated on this core board.

### n2. Untracked script files in repository root
- **Files**: `check_uf2.ps1`, `fix_tasks.ps1`, `set_bootloader_true.ps1`, `restore_bootloader.ps1`
- **Action**: Keep in `scripts/` or add to `.gitignore`.

---

## 5. Overall Summary & Next Actions

1. **LCD Test Firmware (`D:\lcd_test_fk750`)**:
   - Clean, standalone bare-metal test firmware configured with proper PLL3 pixel clock (9.23 MHz), LTDC 480x272 timing, and PH6 backlight enable. Ready for hardware verification when the screen arrives.
2. **EdgeTX Core Firmware (`D:\edgetx`)**:
   - Clean up double `usbStart()` in `tasks.cpp`.
   - Once the physical LCD is attached, remove `return;` in `radio/src/boards/fk750m5/lcd_driver_480.cpp` to enable real-time LVGL rendering on the display.
