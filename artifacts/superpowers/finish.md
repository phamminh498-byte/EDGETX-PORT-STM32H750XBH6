# Finish Summary: Sửa lỗi chấm than vàng trên Windows cho chế độ USB Serial (`VID_0483&PID_5740`)

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. `bDeviceClass = 0x02`, `bDeviceSubClass = 0x02` chỉ áp dụng trong nhánh `case USB_SERIAL_MODE:`, không ảnh hưởng tới `USB_MASS_STORAGE_MODE`, `USB_JOYSTICK_MODE` hay `USB_DFU_MODE`.
- **Minor**: Anh chọn thử chế độ `USB Serial` trên board để xác nhận Windows nhận cổng COM sạch (không còn dấu chấm than vàng).
- **Nit**: Không có.

---

## 2. Verification Commands & Results
1. **Build Firmware**:
   ```powershell
   cmake --build D:\edgetx\build\fk750m5 --target firmware -j8
   ```
   - **Kết quả**: `exit code 0` (`5,617` blocks, `D:\firmware.uf2`).
2. **Nạp `D:\firmware.uf2` vào `G:\` (`EDGETX_UF2`)**: **PASS**.

---

## 3. Summary of Changes
- **[usbd_desc.c](file:///D:/edgetx/radio/src/targets/common/arm/stm32/usbd_desc.c)**: Đặt `bDeviceClass = 0x02` và `bDeviceSubClass = 0x02` trong `USBD_FS_DeviceDescriptor()` khi `getSelectedUsbMode() == USB_SERIAL_MODE`.
