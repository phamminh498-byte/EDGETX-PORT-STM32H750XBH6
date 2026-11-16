# Brainstorm & Plan: Cho phép thoát chế độ USB Storage bằng chạm màn hình hoặc phím `EXIT`

## 1. Brainstorm

### Mục tiêu (Goal)
- Trên mạch **FanKe FK750M5** không có chân phần cứng `USB_VBUS_GPIO` để phát hiện rút cáp USB, nên `usbPlugged()` luôn trả về `1`. Khi chọn `USB Mode = Storage`, EdgeTX ở màn hình `USB Connected` sẽ không tự thoát được.
- Giải pháp triệt để: Thêm cơ chế cho phép **chạm vào màn hình** hoặc **nhấn phím `EXIT`** ngay tại màn hình `USB Connected` (`UsbSDConnected` trong [main.cpp](file:///D:/edgetx/radio/src/main.cpp#L146-L245)) để ngắt USB an toàn (`usbStop()`), đóng màn hình USB và quay trở lại giao diện chính EdgeTX (`edgeTxResume()`).

### Rủi ro & Ràng buộc
- Khi người dùng thoát chủ động, phải đặt `_usbDisabled = true` để `handleUsbConnection()` không tự động bật lại USB Mass Storage ngay ở vòng lặp tiếp theo.
- Không làm ảnh hưởng tới luồng tự ngắt USB khi `!usbPlugged()` trên các board khác.

### Tiêu chí nghiệm thu (Acceptance Criteria)
1. Khi ở màn hình `USB Connected`, chạm vào màn hình hoặc bấm phím `EXIT` (`'7'` trên `COM9`) sẽ ngắt USB Storage trên Windows và quay về giao diện chính EdgeTX.
2. Build thành công `D:\firmware.uf2`, nạp lên board, kiểm tra thực tế và push lên GitHub (`myfork main`).

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Cập nhật `UsbSDConnected` & `handleUsbConnection()` trong [main.cpp](file:///D:/edgetx/radio/src/main.cpp)
- Thêm biến `static volatile bool _usbExitRequested = false;`.
- Trong `UsbSDConnected`:
  - Hiển thị dòng hướng dẫn nhỏ ở phía dưới (`"Tap screen or press EXIT to exit USB"`).
  - Bắt sự kiện chạm (`LV_EVENT_CLICKED` trên `lvobj`) và phím `EXIT` (`onCancel()`) để đặt `_usbExitRequested = true`.
- Trong `handleUsbConnection()`:
  - Khi `usbStarted() && (!usbPlugged() || _usbExitRequested)`: nếu `_usbExitRequested` thì đặt `_usbDisabled = true`, reset cờ, rồi thực hiện `usbStop()`, đóng `usbConnectedWindow`, gọi `edgeTxResume()` và `setSelectedUsbMode(USB_UNSELECTED_MODE)`.

### Bước 2: Build `firmware.uf2` và nạp lên board qua `EDGETX_UF2`
- Build `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` và nạp `D:\firmware.uf2` vào `G:\`.

### Bước 3: Kiểm tra thực tế & Push lên GitHub
- Kiểm tra trên phần cứng + push commit lên `myfork main`.
