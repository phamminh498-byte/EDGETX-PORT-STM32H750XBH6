# Finish Summary: Thoát chế độ USB Storage bằng chạm màn hình hoặc phím EXIT

## 1. Review Pass (Blocker / Major / Minor / Nit)
- **Blocker**: Không có.
- **Major**: Không có. Đã đặt `_usbDisabled = true` khi người dùng chủ động thoát để không bị bật lại USB Storage ngay lập tức vì mạch FanKe không có `USB_VBUS_GPIO`.
- **Minor**: Chức năng chạm / `EXIT` trên `UsbSDConnected` đã được biên dịch và nạp lên board; anh có thể chạm trực tiếp vào màn hình `USB Connected` hoặc bấm `EXIT` để kiểm chứng trực quan.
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
- **[main.cpp](file:///D:/edgetx/radio/src/main.cpp)**:
  - Thêm `_usbExitRequested` trên `UsbSDConnected` (hiện chữ `"Tap screen or press EXIT to exit USB"`, bắt `LV_EVENT_CLICKED` và `onCancel()`).
  - Cập nhật `handleUsbConnection()` để ngắt USB (`usbStop()`) và quay lại giao diện chính (`edgeTxResume()`) khi `_usbExitRequested == true`.
