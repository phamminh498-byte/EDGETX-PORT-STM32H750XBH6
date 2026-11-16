# Brainstorm & Plan: Sửa lỗi chấm than vàng trên Windows cho chế độ USB Serial (`VID_0483&PID_5740`)

## 1. Brainstorm

### Nguyên nhân gốc rễ (Root Cause)
- Trong [usbd_desc.c](file:///D:/edgetx/radio/src/targets/common/arm/stm32/usbd_desc.c#L310-L343), `USBD_FS_DeviceDescriptor()` luôn trả về `bDeviceClass = 0x00`, `bDeviceSubClass = 0x00`, `bDeviceProtocol = 0x00` kể cả khi `getSelectedUsbMode() == USB_SERIAL_MODE`.
- Vì cấu hình CDC trong [usbd_cdc.c](file:///D:/edgetx/radio/src/thirdparty/STM32_USB_Device_Library/Class/CDC/Src/usbd_cdc.c#L169-L176) có 2 interface (`0x00` CDC Control và `0x01` CDC Data) nhưng không có IAD (Interface Association Descriptor), Windows 10/11 nạp `usbccgp.sys` tách 2 interface thành `MI_00` (`Code 10`) và `MI_01` (`Code 28`) và báo chấm than vàng.

### Giải pháp & Tiêu chí nghiệm thu
- Khi `getSelectedUsbMode() == USB_SERIAL_MODE`, đặt `bDeviceClass = 0x02` (Communication Device Class) trong `USBD_FS_DeviceDescriptor()` để Windows gộp toàn bộ CDC device cho `usbser.sys` nhận làm 1 cổng COM chuẩn Plug & Play.
- Build `D:\firmware.uf2`, nạp lên board, kiểm tra ở chế độ USB Serial không còn lỗi `Code 10` / `Code 28`, và push lên GitHub (`myfork main`).

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Cập nhật `USBD_FS_DeviceDescriptor()` trong [usbd_desc.c](file:///D:/edgetx/radio/src/targets/common/arm/stm32/usbd_desc.c)
- Thêm biến `uint8_t dev_class = 0x00;` (mặc định cho MSC/HID/DFU) và đặt `dev_class = 0x02;` trong nhánh `case USB_SERIAL_MODE:`.

### Bước 2: Build `firmware.uf2` và nạp lên board qua `EDGETX_UF2`
- Build `cmake --build D:\edgetx\build\fk750m5 --target firmware -j8` và nạp `D:\firmware.uf2` vào `G:\`.

### Bước 3: Kiểm tra Device Manager & Push lên GitHub
- Kiểm tra `Get-PnpDevice` khi ở chế độ Serial (hoặc kiểm tra descriptor/trạng thái) và push commit lên `myfork main`.
