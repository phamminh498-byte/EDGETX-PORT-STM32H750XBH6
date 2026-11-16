# Brainstorm & Plan: Đưa cả EdgeTX (fk750m5) và RP2040 I2C/SWD Emulator lên GitHub (`EDGETX-PORT`)

## 1. Brainstorm

### Mục tiêu (Goal)
- Gộp dự án **RP2040** (`D:\rp2040_i2c_emulator`, loại bỏ thư mục build `.pio/`) vào trong `D:\edgetx\rp2040_i2c_emulator\`.
- Commit toàn bộ các thay đổi của **EdgeTX (`fk750m5`)** cùng **RP2040** và tài liệu `artifacts/superpowers/` lên nhánh `main` của remote `myfork` (`https://github.com/phamminh498-byte/EDGETX-PORT.git`).

### Rủi ro & Ràng buộc
- Không commit thư mục build `.pio/`, `build/`, hay file tạm (`check_uf2.ps1`), không lộ thông tin nhạy cảm / token.
- Không đẩy lên `origin` (`EdgeTX/edgetx.git`), chỉ đẩy lên `myfork` (`phamminh498-byte/EDGETX-PORT.git`).

### Tiêu chí nghiệm thu (Acceptance Criteria)
1. `D:\edgetx\rp2040_i2c_emulator\` chứa đầy đủ `platformio.ini`, `src/`, `include/`, `lib/`, `test/`, `.gitignore` (không có `.pio/`).
2. `git push myfork main` thành công, không lỗi.
3. `git -C D:\edgetx status` sạch ở các file đã commit và `git ls-remote --heads myfork` khớp với `HEAD` local.

---

## 2. Kế hoạch thực hiện từng bước (Step-by-Step Plan)

### Bước 1: Sao chép `D:\rp2040_i2c_emulator` vào `D:\edgetx\rp2040_i2c_emulator`
- Copy toàn bộ `src/`, `include/`, `lib/`, `test/`, `platformio.ini`, `.gitignore` từ `D:\rp2040_i2c_emulator` sang `D:\edgetx\rp2040_i2c_emulator` (loại trừ `.pio/`).

### Bước 2: Stage và Commit các thay đổi trong `D:\edgetx`
- Stage toàn bộ các file đã chỉnh sửa trong `radio/`, thư mục `rp2040_i2c_emulator/`, và `artifacts/superpowers/` (bỏ qua file tạm `check_uf2.ps1`).
- Tạo commit với nội dung rõ ràng mô tả đầy đủ các tính năng/bản vá đã hoàn thiện (`fk750m5` GT911 touch, UF2 sector-aligned erase, linker `ALIGN(8)`, direct boot to firmware, dark-boot backlight fix, và `rp2040_i2c_emulator` với SWD flasher + 7 virtual keys).

### Bước 3: Push lên GitHub (`myfork main`) & Kiểm tra
- Chạy `git -C D:\edgetx push myfork main`.
- Kiểm tra `git -C D:\edgetx status` và `git -C D:\edgetx ls-remote --heads myfork` để xác nhận commit mới nhất đã lên GitHub.
