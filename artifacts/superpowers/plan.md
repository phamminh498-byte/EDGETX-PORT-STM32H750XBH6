# Brainstorm & Plan: Khôi phục đúng USB Mode (`Storage` / `Joystick` / `Ask`) & bỏ trễ boot 600ms

## 1. Brainstorm

### Nguyên nhân gốc rễ (Root Cause)
- Trong [tasks.cpp](file:///D:/edgetx/radio/src/tasks.cpp#L67-L77) vẫn còn đoạn code debug:
  1. `for (int i=0; i<6; i++) { ledToggleUser(); sleep_ms(100); }` (làm chậm boot 600ms).
  2. `setSelectedUsbMode(USB_SERIAL_MODE); usbStart();` ép EdgeTX vào chế độ USB Serial (`VID_0483&PID_5740`) trước khi `edgeTxInit()` kịp đọc cấu hình `g_eeGeneral.USBMode` (`Storage`), khiến Windows báo chấm than vàng ở `COM10` / `DIY FK750M5 Serial Port`.
- Trong [main.cpp](file:///D:/edgetx/radio/src/main.cpp#L91-L194), `handleUsbConnection()` và menu `STR_USB_JOYSTICK` cũng đang bị ép cứng về `USB_SERIAL_MODE`.
- Trong [usb_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/usb_driver.cpp#L175-L176), `usbStart()` có vòng lặp `for (volatile int d=0; d<3000000; d++);` gây trễ không cần thiết.

### Tiêu chí nghiệm thu (Acceptance Criteria)
1. EdgeTX khởi động nhanh hơn (bỏ 600ms sleep + busy-wait).
2. Khi cắm USB và chọn **Storage**, Windows nhận đúng ổ đĩa USB Mass Storage (`VID_0483&PID_5720`), không còn `COM10` / `DIY FK750M5 Serial Port` báo chấm than vàng.
3. Firmware build thành công (`D:\firmware.uf2`), nạp lên board và cập nhật lên GitHub (`myfork main`).

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Khôi phục logic USB Mode & bỏ trễ boot trong `tasks.cpp`, `main.cpp`, `usb_driver.cpp`
- Sửa [tasks.cpp](file:///D:/edgetx/radio/src/tasks.cpp): bỏ vòng lặp `6 * 100ms` và bỏ ép `USB_SERIAL_MODE` trước `edgeTxInit()`.
- Sửa [main.cpp](file:///D:/edgetx/radio/src/main.cpp): khôi phục `USB_JOYSTICK_MODE` cho `STR_USB_JOYSTICK` và khôi phục `handleUsbConnection()` đọc `g_eeGeneral.USBMode` (mở menu hỏi nếu `USB_UNSELECTED_MODE`).
- Sửa [usb_driver.cpp](file:///D:/edgetx/radio/src/targets/common/arm/stm32/usb_driver.cpp): bỏ `HAL_PCD_DevDisconnect` + vòng lặp `3000000` trong `usbStart()`.

### Bước 2: Build `firmware` và nạp `D:\firmware.uf2` vào board qua `EDGETX_UF2`
- Build `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8`.
- Copy `D:\edgetx\build\fk750m5\firmware.uf2` -> `D:\firmware.uf2`.
- Đưa board vào UF2 Bootloader (`'z'` trên `COM9`) và nạp `D:\firmware.uf2` vào ổ `EDGETX_UF2`.

### Bước 3: Kiểm tra Device Manager trên Windows & Push lên GitHub
- Kiểm tra `Get-PnpDevice` xác nhận không còn `VID_0483&PID_5740` báo lỗi chấm than vàng.
- Commit và push thay đổi lên `myfork main`.
