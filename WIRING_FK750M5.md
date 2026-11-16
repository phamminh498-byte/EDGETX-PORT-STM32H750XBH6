# Sơ đồ kết nối EdgeTX: FanKe FK750M5-XBH6 + RP2040

Tài liệu tổng hợp sơ đồ đấu nối phần cứng đầy đủ cho dự án **EdgeTX (`fk750m5`)** kết hợp **RP2040 I2C/SWD Emulator**, đối chiếu theo [fk750m5.json](radio/src/boards/hw_defs/fk750m5.json), [hal.h](radio/src/targets/fk750m5/hal.h) và [rp2040_i2c_emulator/src/main.cpp](rp2040_i2c_emulator/src/main.cpp).

---

## 1. Sơ đồ khối tổng quan

```text
  [Nút nguồn vỏ] ──▶ GP1 (RP2040) ──▶ GP0 (MOSFET Hold) ──▶ Nguồn 5V/3.3V
                         │  ▲
     GP29 (PWR_KEY) ─────┘  └───── GP28 (PWR_ON)
           │                             ▲
           ▼                             │
       PA4 (P3.14)                   PH12 (P2.40)
  ┌──────────────────────────────────────────────────┐
  │            FanKe STM32H750 (FK750M5)             │
  │                                                  │
  │  P1: PA14(CLK), PA13(DIO) ◀══ SWD ══▶ GP2, GP3   │◀── RP2040
  │  P2: PD12(SCL), PD13(SDA) ◀══ I2C4 ═▶ GP5, GP4   │    (Công tắc SA..SF, SW1..SW6)
  │                                                  │
  │  LCD2 (FPC 40P): RGB LTDC + GT911 Touch (PG3/PG7)│
  │  P2 (SDMMC1): PC8..PC12, PD2 ──▶ Khe thẻ nhớ SD  │
  │  P3 (ADC): PA6, PC3, PC4, PC5 ──▶ 2 Gimbal Stick │
  │  P2/P3 (UART): USART6 / USART2 ─▶ Module RF/ELRS │
  └──────────────────────────────────────────────────┘
```

---

## 2. Kết nối giữa FanKe STM32H750 ↔ RP2040

| Nhóm | Chân FanKe STM32H750 (Header) | Chân RP2040 | Chức năng |
| :--- | :--- | :--- | :--- |
| **SWD Debug / Flash** | `CLK` (`PA14` - `P1.1`) | **`GP2`** (`SWCLK`) | Nạp Bootloader & gửi phím ảo qua SWD |
| | `DIO` (`PA13` - `P1.2`) | **`GP3`** (`SWDIO`) | |
| | `GND` (`P1.3`) | **`GND`** | Mass chung (Bắt buộc nối) |
| **I2C4 (Công tắc & Audio)** | `D12` (`PD12` - `P2.13`) | **`GP5`** (`SCL`) | Đọc giả lập `0x74` (`SW1..6`), `0x75` (`SA..SF`), `0x18` (Audio) |
| | `D13` (`PD13` - `P2.14`) | **`GP4`** (`SDA`) | *(Khuyên dùng trở kéo lên 4.7kΩ lên 3.3V nếu dây dài)* |
| **Quản lý nguồn (Active High)** | `A4` (`PA4` - `P3.14`) | **`GP29`** (`OUT`) | Báo EdgeTX đếm ngược tắt máy & lưu SD |
| | `H12` (`PH12` - `P2.40`) | **`GP28`** (`IN`) | Nhận tín hiệu STM32 đang chạy (`HIGH`) / đã lưu xong (`LOW`) |
| *(Ngoài vỏ -> RP2040)* | — | **`GP1`** (`IN`) | Đọc nút nguồn ngoài vỏ (nhấn = `HIGH` 3.3V qua phân áp) |
| | — | **`GP0`** (`OUT`) | Kích giữ MOSFET cấp nguồn (`HIGH` = giữ, `LOW` = cắt) |
| *(Loa MAX98357A)* | — | **`GP22`** (`GAIN`) | Chỉnh Gain `MAX98357A` |
| | — | **`GP26`** (`SD_MODE`) | Mute/Bật `MAX98357A` |

---

## 3. Kết nối Công tắc vật lý vào RP2040 (Kích xuống `GND`)

| Công tắc | Chân RP2040 | Công tắc | Chân RP2040 |
| :--- | :--- | :--- | :--- |
| **SA** (UP / DOWN) | `GP6` / `GP7` | **SW1** | `GP16` |
| **SB** (UP / DOWN) | `GP8` / `GP9` | **SW2** | `GP17` |
| **SC** (UP / DOWN) | `GP10` / `GP11` | **SW3** | `GP18` |
| **SD** (UP / DOWN) | `GP12` / `GP13` | **SW4** | `GP19` |
| **SE** (2-Pos) | `GP14` | **SW5** | `GP20` |
| **SF** (Momentary) | `GP15` | **SW6** | `GP21` |

### Điều khiển 7 phím điều hướng qua Serial RP2040 (`COM9` - `115200` baud)
- `'1'`: `KEY_SYS`
- `'2'`: `KEY_MODEL` (`MDL`)
- `'3'`: `KEY_TELE`
- `'4'`: `KEY_PAGEUP` (`PAGE<`)
- `'5'`: `KEY_PAGEDN` (`PAGE>`)
- `'6'` hoặc `'k'`: `KEY_ENTER`
- `'7'` hoặc `'x'`: `KEY_EXIT`

---

## 4. Kết nối Ngoại vi trên FanKe STM32H750 (`P2` & `P3`)

### A. Gimbal Sticks, Chiết áp & Điện áp pin (Nối vào Header `P3`)
| Kênh EdgeTX | Chân MCU | Vị trí Header `P3` | Ghi chú |
| :--- | :--- | :--- | :--- |
| **LH** (Stick Trái Ngang) | `PA6` | `P3.46` (`A6`) | ADC1 (0 – 3.3V) |
| **LV** (Stick Trái Dọc) | `PC3` | `P3.25` (`C3`) | ADC1 (0 – 3.3V) |
| **RV** (Stick Phải Dọc) | `PC4` | `P3.11` (`C4`) | ADC1 (0 – 3.3V) |
| **RH** (Stick Phải Ngang) | `PC5` | `P3.12` (`C5`) | ADC1 (0 – 3.3V) |
| **P1** (Pot `S1`) | `PC1` | `P3.24` (`C1`) | ADC1 (0 – 3.3V) |
| **P2** (Pot `S2`) | `PB1` | `P3.9` (`B1`) | ADC1 (0 – 3.3V) |
| **VBAT** (Đo áp Pin) | `PB0` | `P3.10` (`B0`) | Qua cầu phân áp về ≤ 3.3V |

### B. Các phím bấm điều hướng trực tiếp trên STM32 (Active Low - nối xuống `GND`)
| Phím EdgeTX | Chân MCU | Vị trí Header |
| :--- | :--- | :--- |
| **EXIT** | `PB8` | `P3.34` (`B8`) |
| **PAGE<** (`PAGEUP`) | `PB9` | `P3.33` (`B9`) |
| **PAGEDN** (`PAGE>`) | `PA8` | `P2.17` (`A8`) |
| **ENTER** | `PG12` | `P3.43` (`G12`) |
| **MDL** (`KEY_MODEL`) | `PE3` | `P3.29` (`E3`) |
| **TELE** (`KEY_TELE`) | `PE2` | `P3.35` (`E2`) |
| **SYS** (`KEY_SYS`) | `PB2` | `P3.15` (`B2`) |

### C. Thẻ nhớ MicroSD (`SDMMC1` - trên Header `P2`)
| Tín hiệu SD | Chân MCU | Vị trí Header `P2` |
| :--- | :--- | :--- |
| `SDMMC1_D0` | `PC8` | `P2.46` (`C8`) |
| `SDMMC1_D1` | `PC9` | `P2.47` (`C9`) |
| `SDMMC1_D2` | `PC10` | `P2.42` (`C10`) |
| `SDMMC1_D3` | `PC11` | `P2.43` (`C11`) |
| `SDMMC1_CK` | `PC12` | `P2.45` (`C12`) |
| `SDMMC1_CMD` | `PD2` | `P2.44` (`D2`) |

### D. Module RF (ELRS/CRSF), Rung & LED
| Chức năng | Chân MCU | Vị trí Header |
| :--- | :--- | :--- |
| **Internal Module (`USART6`)** | `PG14` (`TX`), `PG9` (`RX`), `PB13` (`PWR`) | `P3.41` (`G14`), `P2.32` (`G9`), `P2.10` (`B13`) |
| **External Module (`USART2` / `TIM5`)** | `PA2` (`TX`), `PA3` (`RX`), `PD4` (`PWR`) | `P3.26` (`A2`), `P3.16` (`A3`), `P2.25` (`D4`) |
| **Haptic (Rung)** | `PC7` (`TIM3_CH2`) | `P2.18` (`C7`) |
| **RGB LED Strip (WS2812)** | `PA0` (`TIM2_CH1`) | `P3.18` (`A0`) |
| **Màn hình + Cảm ứng GT911** | Cắm trực tiếp cáp FPC 40P vào cổng **`LCD2`** trên mạch FanKe | Đã nối sẵn trên PCB (`PG3` SCL, `PG7` SDA, `PI11` INT, `PI10` RST, `PH6` BL) |
