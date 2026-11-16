# Báo cáo Rà soát Toàn bộ Schematic FanKe `FK750M5-XBH6-V1.1` & Đối chiếu Pinout EdgeTX

## 1. Bảng Sơ đồ Chân Header thực tế trên mạch FanKe (`P1`, `P2`, `P3`)

Theo tài liệu [FK750M5-XBH6-V1.1 原理图.pdf](file:///D:/反客STM32H750XBH6核心板（型号FK750M5-XBH6带SDRAM）/4.原理图和机械尺寸/直插排针款/FK750M5-XBH6-V1.1%20原理图.pdf) (Trang 1 & 2) và ảnh in lụa [丝印图-正面.png](file:///D:/反客STM32H750XBH6核心板（型号FK750M5-XBH6带SDRAM）/4.原理图和机械尺寸/直插排针款/丝印图-正面.png), [丝印图-反面.png](file:///D:/反客STM32H750XBH6核心板（型号FK750M5-XBH6带SDRAM）/4.原理图和机械尺寸/直插排针款/丝印图-反面.png):

> [!IMPORTANT]
> **Ghi chú số 4 trên Schematic FanKe:**
> *"4. 被RGB接口、SPI液晶接口、以及QSPI Flash占用的引脚没有引出"*
> *(Tất cả các chân đã dùng cho cổng màn hình RGB 40P, màn hình SPI FPC10P và QSPI Flash W25Q64 đều **KHÔNG** được đưa ra 2 hàng rào `P2` và `P3`).*

### 1.1. Cụm Header `P1` (2x4P ở cạnh phải mạch - Debug & UART1)
| Chân `P1` | Ký hiệu in lụa | Chân MCU | Chức năng trên FanKe |
| :--- | :--- | :--- | :--- |
| Pin 1 | `CLK` | **`PA14`** | `JTCK / SWCLK` (Debug Clock) |
| Pin 2 | `DIO` | **`PA13`** | `JTMS / SWDIO` (Debug Data) |
| Pin 3 | `GND` | `GND` | Mass chung |
| Pin 4 | `5V` | `+5V` | Nguồn 5V |
| Pin 5 | `RX` | **`PA10`** | `USART1_RX` |
| Pin 6 | `TX` | **`PA9`** | `USART1_TX` |
| Pin 7 | `RST` | `NRST` | Chân Reset phần cứng MCU |
| Pin 8 | `3V3` | `+3.3V` | Nguồn 3.3V |

### 1.2. Cụm Header `P2` (2x24P = 48 chân, cạnh trên)
| Cặp chân (Lẻ / Chẵn) | Hàng Ngoài (Số lẻ) | Hàng Trong (Số chẵn) | Ghi chú trên Schematic FanKe |
| :--- | :--- | :--- | :--- |
| 1 / 2 | `3V3` | `3V3` | Nguồn +3.3V |
| 3 / 4 | `5V` | `5V` | Nguồn +5V |
| 5 / 6 | `H7` (`PH7`) | `A11` (`PA11`) | `PH7` = `DCMI_D9` / **`I2C3_SCL (AF4)`**; `PA11` = `USB_DM` |
| 7 / 8 | `B12` (`PB12`) | `A12` (`PA12`) | `PA12` = `USB_DP` |
| 9 / 10 | `B15` (`PB15`) | `B13` (`PB13`) | |
| 11 / 12 | `D11` (`PD11`) | `B14` (`PB14`) | |
| **13 / 14** | **`D12` (`PD12`)** | **`D13` (`PD13`)** | **Cặp sát nhau: Hardware `I2C4_SCL` (`PD12`) & `I2C4_SDA` (`PD13`) (`AF4`)!** |
| **15 / 16** | **`B11` (`PB11`)** | **`B10` (`PB10`)** | **Cặp sát nhau: Hardware `I2C2_SDA` (`PB11`) & `I2C2_SCL` (`PB10`) (`AF4`)!** |
| 17 / 18 | `A8` (`PA8`) | `C7` (`PC7`) | `PA8` = `DCMI_XCLK`; `PC7` = `DCMI_D1` |
| 19 / 20 | `A9` (`PA9`) | `C6` (`PC6`) | `PA9` = `USART1_TX`; `PC6` = `DCMI_D0` |
| 21 / 22 | `I0` (`PI0`) | `A10` (`PA10`) | `PA10` = `USART1_RX` |
| 23 / 24 | `D3` (`PD3`) | `I1` (`PI1`) | `PD3` = `DCMI_D5` |
| 25 / 26 | `D4` (`PD4`) | `I2` (`PI2`) | |
| 27 / 28 | `I3` (`PI3`) | `A15` (`PA15`) | `PA15` = `JTDI` |
| 29 / 30 | `D7` (`PD7`) | `D6` (`PD6`) | |
| 31 / 32 | `D5` (`PD5`) | `G9` (`PG9`) | `PG9` = `DCMI_VSYNC` |
| 33 / 34 | `G11` (`PG11`) | `H13` (`PH13`) | `PG11` = `DCMI_D3` |
| 35 / 36 | `I5` (`PI5`) | `H8` (`PH8`) | `PH8` = `DCMI_HSYNC` / **`I2C3_SDA (AF4)`** |
| 37 / 38 | `H9` (`PH9`) | `H10` (`PH10`) | `PH9` = `DCMI_D0`; `PH10` = `DCMI_D1` |
| 39 / 40 | `H11` (`PH11`) | **`H12` (`PH12`)** | `PH12` = **`PWR_ON_GPIO`** |
| 41 / 42 | `H14` (`PH14`) | `C10` (`PC10`) | `PC10` = **`SDMMC1_D2`** (Thẻ nhớ SD!) |
| 43 / 44 | `C11` (`PC11`) | `D2` (`PD2`) | `PC11` = **`SDMMC1_D3`**, `PD2` = **`SDMMC1_CMD`** (Thẻ nhớ SD!) |
| 45 / 46 | `C12` (`PC12`) | `C8` (`PC8`) | `PC12` = **`SDMMC1_CK`**, `PC8` = **`SDMMC1_D0`** (Thẻ nhớ SD!) |
| 47 / 48 | `C9` (`PC9`) | `GND` | `PC9` = **`SDMMC1_D1`** (Thẻ nhớ SD!) |

### 1.3. Cụm Header `P3` (2x24P = 48 chân, cạnh dưới)
| Cặp chân (Lẻ / Chẵn) | Hàng Trong (Số lẻ) | Hàng Ngoài (Số chẵn) | Ghi chú trên Schematic FanKe |
| :--- | :--- | :--- | :--- |
| 1..6 | `GND` (1, 3, 5) | `GND` (2, 4, 6) | 6 chân GND bên trái |
| 7 / 8 | `Vref` (`VREF+`) | `VBT` (`VBAT`) | Chân điện áp tham chiếu ADC & Pin RTC |
| 9 / 10 | `B1` (`PB1`) | `B0` (`PB0`) | `ADC12_INP5` / `ADC12_INP9` |
| 11 / 12 | `C4` (`PC4`) | `C5` (`PC5`) | `ADC12_INP4` / `ADC12_INP8` |
| 13 / 14 | `A5` (`PA5`) | **`A4` (`PA4`)** | `PA4` = **`PWR_SWITCH_GPIO`** (`DCMI_HSYNC`) |
| 15 / 16 | `B2` (`PB2`) | `A3` (`PA3`) | |
| 17 / 18 | `A7` (`PA7`) | `A0` (`PA0`) | `PA7` = `DCMI_PIXCLK` |
| 19 / 20 | `A1C` (`PA1_C`) | `C3C` (`PC3_C`) | Chân Analog trực tiếp |
| 21 / 22 | `C2C` (`PC2_C`) | `A0C` (`PA0_C`) | Chân Analog trực tiếp |
| 23 / 24 | `A1` (`PA1`) | `C1` (`PC1`) | |
| 25 / 26 | `C3` (`PC3`) | `A2` (`PA2`) | |
| 27 / 28 | `E4` (`PE4`) | `C2` (`PC2`) | `PE4` = `DCMI_D4` |
| 29 / 30 | `E3` (`PE3`) | `E5` (`PE5`) | `PE5` = `DCMI_D6` |
| 31 / 32 | `I9` (`PI9`) | `I8` (`PI8`) | `PI8` = LED Đỏ |
| **33 / 34** | **`B9` (`PB9`)** | **`B8` (`PB8`)** | **Cặp sát nhau: Hardware `I2C1_SDA` (`PB9`) & `I2C1_SCL` (`PB8`) (`AF4`)!** |
| 35 / 36 | `E2` (`PE2`) | `B7` (`PB7`) | `PB7` = `DCMI_VSYNC` / `I2C1_SDA (AF4)` |
| 37 / 38 | `B5` (`PB5`) | `B6` (`PB6`) | `PB6` = `DCMI_D5` / `I2C1_SCL (AF4)` |
| 39 / 40 | `E6` (`PE6`) | `B3` (`PB3`) | `PE6` = `DCMI_D7`; `PB3` = `JTDO` |
| 41 / 42 | `G14` (`PG14`) | `B4` (`PB4`) | `PB4` = `NJTRST` |
| 43 / 44 | `G12` (`PG12`) | `G13` (`PG13`) | |
| 45 / 46 | `I7` (`PI7`) | `A6` (`PA6`) | `PI7` = `DCMI_D7` |
| 47 / 48 | `I4` (`PI4`) | `I6` (`PI6`) | `PI4` = `DCMI_D5`; `PI6` = `DCMI_D6` |

---

## 2. Các Chân Nội bộ Trên Mạch FanKe (KHÔNG ra Header `P2`/`P3`)

1. **Màn hình RGB 40-pin FPC (`LCD2`):**
   - **Đồng bộ & Clock:** `PI14` (`LCD_CLK`), `PI12` (`LCD_HSYNC`), `PI13` (`LCD_VSYNC`), `PK7` (`LCD_DE`), `PH6` (`LCD_BL` - Đèn nền).
   - **Red (`R0`..`R7`):** `PI15`, `PJ0`, `PJ1`, `PJ2`, `PJ3`, `PJ4`, `PJ5`, `PJ6`.
   - **Green (`G0`..`G7`):** `PJ7`, **`PJ8`**, `PJ9`, **`PG10`**, `PH15`, **`PH4`**, `PK1`, `PK2`.
   - **Blue (`B0`..`B7`):** **`PJ12`**, `PJ13`, `PJ14`, `PJ15`, `PK3`, `PK4`, `PK5`, `PK6`.
   - **Cảm ứng trên cáp FPC `LCD2` (Pin 37..40):**
     - `PG3` (`TOUCH_SCLK` - Pin 39, có trở kéo lên 4.7k `R24`)
     - `PG7` (`TOUCH_SDA` - Pin 40, có trở kéo lên 4.7k `R23`)
     - `PI11` (`TOUCH_INT` - Pin 37)
     - `PI10` (`TOUCH_RST` - Pin 38)
2. **Màn hình SPI 10-pin FPC (`LCD1`):**
   - `PH5` (`SPI5_NSS`), `PK0` (`SPI5_SCK`), `PJ10` (`SPI5_MOSI`), `PJ11` (`LCD_DC`), `PH6` (`LCD_BL`).
3. **QSPI Flash `W25Q64JVSSIQ` (`U4` - 8MB):**
   - `PF10` (`CLK`), `PG6` (`CS`), `PF8` (`IO0`), `PF9` (`IO1`), `PF7` (`IO2`), `PF6` (`IO3`).
4. **SDRAM `W9825G6KH-6` (`U3` - 32MB, FMC Bank 1):**
   - `PC0` (`SDNWE`), **`PH2` (`SDCKE0`)**, **`PH3` (`SDNE0`)**, `PG8` (`SDCLK`), `PG15` (`SDNCAS`), `PF11` (`SDNRAS`), `PE0`/`PE1` (`NBL0`/`NBL1`), `PG4`/`PG5` (`BA0`/`BA1`), `PF0..PF5` (`A0..A5`), `PF12..PF15` (`A6..A9`), **`PG0..PG2` (`A10..A12`)**, `PD14`/`PD15`/`PD0`/`PD1` (`D0..D3`), `PE7..PE15` (`D4..D12`), `PD8..PD10` (`D13..D15`).
5. **LED & Nút nhấn trên board (`LED1`, `KEY1`):**
   - `LED1` (Blue LED): **`PC13`** (Active Low - nối tiếp trở 10k `R15` lên 3.3V).
   - `KEY1` (Nút bấm User cạnh cổng USB): **`PA15`** (Active High - bình thường kéo xuống GND qua trở 22k `R5`, khi bấm nối lên `3V3` qua trở 1k `R2`).

---

## 3. Tất cả Xung đột Phần cứng (Pin Conflicts) Phát hiện khi Rà soát Code `fk750m5`

Qua đối chiếu toàn bộ schematic FanKe với `hal.h`, `fk750m5.json` và `hal_settings.h`, có **7 xung đột phần cứng nghiêm trọng** cần xử lý:

| STT | Chân MCU | Đang khai báo trong EdgeTX (`fk750m5`) | Thực tế trên Schematic FanKe `FK750M5-XBH6` | Hậu quả nếu không sửa | Giải pháp |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | **`PG7` & `PG3`** | `I2C_B1` (`I2C3` `AF4`) trong `hal.h` | Chỉ đi ra cáp FPC `LCD2` (chân 39, 40), **không ra header `P2`/`P3`**, và **không có chức năng phần cứng `I2C3`** trên STM32H750 (FanKe ghi rõ là `"软件IIC"` - I2C phần mềm)! | Không thể cắm dây từ RP2040 vào header; gọi `i2c_init(I2C_Bus_1)` với `I2C3` trên `PG3`/`PG7` sẽ không hoạt động! | Đổi `I2C_B1` sang **`I2C4` trên `PD12` (`SCL`) & `PD13` (`SDA`)** (nằm sát nhau ở chân 13 & 14 của `P2`, hoàn toàn trống) hoặc **`I2C1` trên `PB8` (`SCL`) & `PB9` (`SDA`)** (chân 34 & 33 của `P3`). |
| **2** | **`PG10`** | `IO_RESET_GPIO` trong `hal.h:72` | Chân **`LCD_G3`** (Bit 3 màu Xanh lá của màn hình RGB LTDC)! | Khi `bsp_io_init()` hoặc `_expanders_reset()` chạy, `gpio_init(PG10, GPIO_OUT)` sẽ cướp chân `PG10` khỏi LTDC (`AF9`), làm sai màu màn hình! | Đổi `IO_RESET_GPIO` sang `GPIO_UNDEF` (hoặc không gọi `_expanders_reset()` vì dùng RP2040 giả lập I2C). |
| **3** | **`PH3`** | `ADC_INPUT_VBAT` (`ADC3_INP14`) trong `fk750m5.json:94` | Chân **`FMC_SDNE0`** (Chip Select của RAM ngoài 32MB SDRAM `U3`)! | **CỰC KỲ NGHIÊM TRỌNG:** Nếu bật `adcInit()`, nó sẽ cấu hình `PH3` thành `LL_GPIO_MODE_ANALOG`, ngắt Chip Select của SDRAM ngay lập tức $\rightarrow$ **CPU mất toàn bộ 32MB SDRAM (`0xC0000000`) và treo cứng (HardFault) ngay lập tức!** | Đổi chân đo áp pin `VBAT` trong `fk750m5.json` từ `PH3` sang chân ADC trống trên header `P3` (ví dụ **`PB0` / `ADC12_INP9`** hoặc **`PA0_C` / ` PA1_C`**). |
| **4** | **`PG2`** | `KEY_TELE` (`LL_GPIO_PIN_2` trên `GPIOG`) trong `fk750m5.json:302` | Chân **`FMC_A12`** (Bit địa chỉ A12 của RAM ngoài 32MB SDRAM `U3`)! | **CỰC KỲ NGHIÊM TRỌNG:** Khi `boardInit()` gọi `keysInit()` $\rightarrow$ `_init_keys()`, nó cấu hình **`PG2` thành `LL_GPIO_MODE_INPUT`**, phá hỏng đường địa chỉ `A12` của SDRAM ngay khi Firmware vừa khởi động! **Đây chính là một trong các nguyên nhân trực tiếp gây trắng màn / treo máy khi nhảy vào Firmware!** | Đổi `KEY_TELE` trong `fk750m5.json` sang chân GPIO trống trên header (ví dụ **`PE2`** hoặc **`PG13`**). |
| **5** | **`PH4`** | `TRAINER_DETECT_GPIO` trong `fk750m5.json:473` | Chân **`LCD_G5`** (Bit 5 màu Xanh lá của màn hình RGB LTDC)! | Nếu bật `init_trainer()`, `PH4` bị chuyển thành Input, làm mất bit `G5` của màn hình LCD. | Đổi `trainer_detect_gpio` trong `fk750m5.json` sang chân trống (hoặc bỏ). |
| **6** | **`PJ8`** | `ROTARY_ENCODER_GPIO_B` trong `fk750m5.json:426` | Chân **`LCD_G1`** (Bit 1 màu Xanh lá của màn hình RGB LTDC)! | Nếu bật `rotaryEncoderInit()`, `PJ8` bị chuyển thành Input EXTI, làm mất bit `G1` của màn hình LCD. | Đổi `rotary_encoder_gpio_b` sang chân trống trên header (ví dụ `PI6` / `PI4`). |
| **7** | **`PJ12`** | `LCD_RESET_GPIO` trong `hal.h:124` | Chân **`LCD_B0`** (Bit 0 màu Xanh dương của màn hình RGB LTDC)! | Nếu gọi `lcdSpiConfig()`, `PJ12` bị kéo thành GPIO Output. | Không dùng `PJ12` làm `LCD_RESET_GPIO`. |

---

## 4. Giải thích Tại sao Firmware bị Trắng màn hình sau khi nạp UF2

Khi rà soát kết hợp code khởi động và sơ đồ mạch FanKe, nguyên nhân Firmware bị trắng màn hình ngay sau khi Bootloader nhảy sang nằm ở **2 lỗi cộng hưởng**:

1. **Lỗi phần cứng do `keysInit()` phá hủy chân địa chỉ SDRAM `FMC_A12` (`PG2`):**
   - Trong `boardInit()` (dòng 210 của `board.cpp`), hàm `keysInit()` được gọi.
   - `keysInit()` chạy `_init_keys()` (sinh ra từ `fk750m5.json`), cấu hình chân **`PG2`** thành `LL_GPIO_MODE_INPUT` với Pull-Up.
   - Nhưng trên mạch FanKe, **`PG2` là chân `FMC_A12` của chip SDRAM 32MB (`U3`)** (nơi chứa toàn bộ `.text` code của Firmware vừa được copy lên `0xC0000000` và framebuffer của LCD)!
   - Ngay khi `PG2` bị biến thành GPIO Input, bus địa chỉ SDRAM bị hỏng $\rightarrow$ CPU đọc lệnh từ SDRAM (`0xC0000000`) bị rác và rơi vào **HardFault** ngay lập tức trước khi kịp khởi tạo màn hình `lcdInit()`!
   - Lúc đó `backlightLowInit()` (dòng 170) vừa bật đèn nền `PH6` lên, trong khi LTDC chưa chạy $\rightarrow$ **Màn hình sáng trắng xóa!**
2. **Lỗi thiếu `SCB_InvalidateICache()` và `SCB_CleanInvalidateDCache()` khi nhảy từ Bootloader sang Firmware:**
   - Sau khi `naked_copy` chép code từ QSPI (`0x90000000`) sang SDRAM (`0xC0000000`), `system_init.c` chỉ gọi `SCB_CleanDCache()` mà quên gọi `SCB_InvalidateICache()`, khiến I-Cache có thể giữ lệnh cũ.

---

## 5. Đề xuất Sơ đồ Đấu nối Chuẩn giữa RP2040 và Header FanKe

Để không đụng vào bất kỳ chân phím bấm (`PB8`, `PB9`) hay chân hệ thống nào, cặp chân **Hardware I2C** lý tưởng nhất trên header FanKe là:

- **Lựa chọn A (Khuyên dùng - dùng `I2C4` trên Header `P2`, hoàn toàn độc lập, không trùng `KEY_EXIT`/`KEY_PAGEUP`):**
  - **`D12` (`PD12` - `I2C4_SCL`)** và **`D13` (`PD13` - `I2C4_SDA`)** — Nằm **đối diện sát nhau** tại cặp chân số 13 & 14 của Header `P2` (tính từ trái sang: cặp 1 là `3V3`, cặp 2 là `5V`, cặp 3 là `H7/A11`, cặp 4 là `B12/A12`, cặp 5 là `B15/B13`, cặp 6 là `D11/B14`, **cặp 7 là `D12/D13`**).
- **Lựa chọn B (Dùng `I2C1` trên Header `P3`):**
  - **`B8` (`PB8` - `I2C1_SCL`)** và **`B9` (`PB9` - `I2C1_SDA`)** — Nằm **đối diện sát nhau** tại cặp chân số 33 & 34 của Header `P3` (nhưng cần bỏ khai báo `PB8`/`PB9` khỏi `KEY_EXIT`/`KEY_PAGEUP` trong `fk750m5.json`).
