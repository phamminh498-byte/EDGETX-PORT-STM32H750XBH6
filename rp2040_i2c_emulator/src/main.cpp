#include <Arduino.h>
#include <hardware/i2c.h>
#include <hardware/gpio.h>
#include <hardware/irq.h>
#include "pico/multicore.h"
#include "swd_dap.h"

/*
 * RP2040 Multi I2C Slave Emulator, Power Management & On-board SWD Debugger:
 *   1. 0x74: PCA9555 - Function Switches (SW1..SW6)
 *   2. 0x75: PCA9555 - Standard Switches (SA..SF) & Trims
 *   3. 0x18: TAS2505 - Audio DAC & Amp (Đọc Volume để chỉnh Gain / Mute cho MAX98357A)
 *   4. Power Management (KÍCH DƯƠNG / ACTIVE HIGH):
 *      - GP0: PIN_MOSFET_HOLD (HIGH = Giữ MOSFET mở nguồn, LOW = Ngắt nguồn toàn bộ)
 *      - GP1: PIN_BTN_READ (Đọc nút bấm ngoài vỏ qua trở phân áp: nhấn nút = HIGH; giữ 2s để tắt máy)
 *      - GP29: PIN_TO_EDGETX_KEY (Kéo HIGH báo sang PA4 của STM32H750 hiện đếm ngược & lưu SD)
 *      - GP28: PIN_FROM_EDGETX_ON (Đọc PH12 từ STM32: HIGH = đang chạy, LOW = đã lưu SD xong, an toàn để tắt)
 *   5. Onboard SWD Debugger (Core 1):
 *      - GP2: SWCLK -> Nối chân CLK (PA14) trên Header P1 của FanKe STM32H750
 *      - GP3: SWDIO -> Nối chân DIO (PA13) trên Header P1 của FanKe STM32H750
 *
 * I2C Pins (Nối sang Header P2 của FanKe STM32H750 - I2C4):
 *   - GP4: I2C SDA -> Nối chân D13 (PD13 - chân 14 của P2)
 *   - GP5: I2C SCL -> Nối chân D12 (PD12 - chân 13 của P2)
 *
 * MAX98357A Control Pins (Chuyển sang GP22/GP26 để nhường GP2/GP3 cho SWD):
 *   - GP22: GAIN (High: 6dB, Float/Input: 9dB, Low: 12dB)
 *   - GP26: SD_MODE (Shutdown / Mute: LOW = Mute, HIGH = Bật)
 */

#define I2C_ADDR_TAS2505 0x18  // Audio DAC / Amp
#define I2C_ADDR_EXP1    0x74  // Function switches SW1-SW6
#define I2C_ADDR_EXP2    0x75  // Standard switches SA..SF + Trims

#define SDA_PIN          4
#define SCL_PIN          5

#define MAX_GAIN_PIN     22  // Điều khiển Gain MAX98357A (đổi từ GP2 sang GP22 để GP2 dùng cho SWCLK)
#define MAX_SD_PIN       26  // Điều khiển Mute/Shutdown MAX98357A (đổi từ GP3 sang GP26 để GP3 dùng cho SWDIO)
#define PIN_BOOTLOADER_BTN 27 // GP27: Kéo xuống GND để đưa STM32H750 vào UF2 Bootloader qua SWD
#define PIN_RGB_LED      23  // GP23: Đèn RGB WS2812 trên bo YD-RP2040 (bản màu đen)

// Power Management Pins (KÍCH DƯƠNG - ACTIVE HIGH)
#define PIN_MOSFET_HOLD    0   // GP0: Xuất HIGH kích MOSFET dẫn điện, xuất LOW để ngắt
#define PIN_BTN_READ       1   // GP1: Đọc nút nhấn nhả ngoài vỏ (Nhấn = HIGH)
#define PIN_FROM_EDGETX_ON 28  // GP28: Nhận tín hiệu PWR_ON (PH12) từ STM32 EdgeTX
#define PIN_TO_EDGETX_KEY  29  // GP29: Xuất tín hiệu PWR_KEY (PA4) sang STM32 EdgeTX

// PCA9555 Registers
#define REG_INPUT_PORT0     0x00
#define REG_INPUT_PORT1     0x01
#define REG_OUTPUT_PORT0    0x02
#define REG_OUTPUT_PORT1    0x03
#define REG_POLARITY_PORT0  0x04
#define REG_POLARITY_PORT1  0x05
#define REG_CONFIG_PORT0    0x06
#define REG_CONFIG_PORT1    0x07
#define REG_FS_INPUT_PORT0  0x10  // Virtual register on 0x75 for SW1..SW6 (avoids I2C addr rotation)

// Switch Pins on RP2040 (Gạt xuống GND khi bật)
#define PIN_SW_SA_UP    6   // GP6  -> SA UP
#define PIN_SW_SA_DN    7   // GP7  -> SA DOWN
#define PIN_SW_SB_UP    8   // GP8  -> SB UP
#define PIN_SW_SB_DN    9   // GP9  -> SB DOWN
#define PIN_SW_SC_UP    10  // GP10 -> SC UP
#define PIN_SW_SC_DN    11  // GP11 -> SC DOWN
#define PIN_SW_SD_UP    12  // GP12 -> SD UP
#define PIN_SW_SD_DN    13  // GP13 -> SD DOWN
#define PIN_SW_SE_2P    14  // GP14 -> SE (2-pos)
#define PIN_SW_SF_MOM   15  // GP15 -> SF (Toggle / Momentary)

// SW1 - SW6 (Function switches) on 0x74
#define PIN_SW1         16  // GP16 -> SW1
#define PIN_SW2         17  // GP17 -> SW2
#define PIN_SW3         18  // GP18 -> SW3
#define PIN_SW4         19  // GP19 -> SW4
#define PIN_SW5         20  // GP20 -> SW5
#define PIN_SW6         21  // GP21 -> SW6

// EdgeTX Virtual Keys (g_virtual_keys @ 0x24000128 on STM32H750)
#define EDGETX_G_VIRTUAL_KEYS_ADDR  0x24000128UL
#define EDGETX_KEY_EXIT             (1UL << 1)   // 0x0002
#define EDGETX_KEY_ENTER            (1UL << 2)   // 0x0004
#define EDGETX_KEY_PAGEUP           (1UL << 3)   // 0x0008 (PAGE<)
#define EDGETX_KEY_PAGEDN           (1UL << 4)   // 0x0010 (PAGE>)
#define EDGETX_KEY_MODEL            (1UL << 11)  // 0x0800 (MDL)
#define EDGETX_KEY_TELE             (1UL << 12)  // 0x1000 (TELE)
#define EDGETX_KEY_SYS              (1UL << 13)  // 0x2000 (SYS)

SWD_BitBang swd;

// Cấu trúc thanh ghi PCA9555
struct PCA95xx {
  uint8_t currentReg;
  uint16_t input;
  uint16_t output;
  uint16_t polarity;
  uint16_t config;
  uint8_t readIdx;
  uint8_t writeIdx;
};

volatile PCA95xx chip74;
volatile PCA95xx chip75;

// Cấu trúc lưu trạng thái giả lập TAS2505
struct TAS2505_State {
  uint8_t page;
  uint8_t reg;
  uint8_t writeIdx;
  uint8_t spk_vol;    // 0x00: Max, 0xFE: Mute
  uint8_t hp_vol;
};

volatile TAS2505_State tas;

static const uint8_t SLAVE_ADDR_LIST[] = {
  I2C_ADDR_EXP2,    // 0x75 (Switches SA..SF)
  I2C_ADDR_EXP1,    // 0x74 (SW1..SW6)
  I2C_ADDR_TAS2505  // 0x18 (Audio TAS2505)
};
#define NUM_SLAVE_ADDRS (sizeof(SLAVE_ADDR_LIST) / sizeof(SLAVE_ADDR_LIST[0]))
volatile uint8_t slaveAddrIndex = 0;
volatile uint8_t activeSlaveAddr = I2C_ADDR_EXP2;

// Trạng thái Power Management State Machine
enum PowerState {
  PWR_NORMAL_RUNNING,
  PWR_SHUTDOWN_REQUESTED,
  PWR_WAIT_EDGETX_SAFE,
  PWR_KILL_POWER
};

static PowerState currentPwrState = PWR_NORMAL_RUNNING;
static unsigned long btnPressStartTime = 0;
static bool btnWasPressed = false;
static unsigned long shutdownStartTime = 0;
static volatile unsigned long lastI2cActivityMs = 0;

// Gửi 1 LED WS2812B trên GP23 (không cần thư viện ngoài, chuẩn 133MHz RP2040)
static void ws2812_set_rgb(uint8_t r, uint8_t g, uint8_t b) {
  uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;
  uint32_t mask = (1UL << PIN_RGB_LED);
  noInterrupts();
  for (int i = 23; i >= 0; i--) {
    sio_hw->gpio_set = mask;
    if (grb & (1UL << i)) {
      // Bit 1: ~800ns HIGH, ~450ns LOW (@133MHz)
      for (int n = 0; n < 26; n++) __asm volatile("nop");
      sio_hw->gpio_clr = mask;
      for (int n = 0; n < 12; n++) __asm volatile("nop");
    } else {
      // Bit 0: ~350ns HIGH, ~900ns LOW (@133MHz)
      for (int n = 0; n < 10; n++) __asm volatile("nop");
      sio_hw->gpio_clr = mask;
      for (int n = 0; n < 28; n++) __asm volatile("nop");
    }
  }
  interrupts();
}

static void update_rgb_status() {
  static unsigned long lastUpdate = 0;
  static uint8_t prevR = 255, prevG = 255, prevB = 255;
  unsigned long now = millis();
  if (now - lastUpdate < 80) return;
  lastUpdate = now;

  uint8_t r = 0, g = 0, b = 0;
  if (currentPwrState == PWR_SHUTDOWN_REQUESTED || currentPwrState == PWR_KILL_POWER) {
    // Báo sắp tắt nguồn: Nháy Đỏ nhanh
    if ((now / 120) % 2 == 0) { r = 60; g = 0; b = 0; }
  } else if (lastI2cActivityMs != 0 && (now - lastI2cActivityMs) < 700) {
    // Đã kết nối với EdgeTX (I2C đang hoạt động): Xanh lá
    r = 0; g = 40; b = 0;
  } else if (now < 2000 && lastI2cActivityMs == 0) {
    // Đang mở nguồn: Vàng
    r = 45; g = 30; b = 0;
  } else {
    // Đang ở UF2 Bootloader (I2C tạm ngưng): Xanh dương
    r = 0; g = 10; b = 50;
  }

  if (r != prevR || g != prevG || b != prevB) {
    prevR = r; prevG = g; prevB = b;
    ws2812_set_rgb(r, g, b);
  }
}

void initChip(volatile PCA95xx &chip) {
  chip.currentReg = 0x00;
  chip.input = 0xFFFF;
  chip.output = 0x0000;
  chip.polarity = 0x0000;
  chip.config = 0xFFFF;
  chip.readIdx = 0;
  chip.writeIdx = 0;
}

void update_max98357a_volume() {
  if (tas.spk_vol >= 0xFE) {
    digitalWrite(MAX_SD_PIN, LOW); // Mute
  } else {
    digitalWrite(MAX_SD_PIN, HIGH); // Bật IC

    if (tas.spk_vol < 30) {
      pinMode(MAX_GAIN_PIN, OUTPUT);
      digitalWrite(MAX_GAIN_PIN, LOW);   // 12 dB (To)
    } else if (tas.spk_vol < 60) {
      pinMode(MAX_GAIN_PIN, INPUT);      // 9 dB (Mặc định)
    } else {
      pinMode(MAX_GAIN_PIN, OUTPUT);
      digitalWrite(MAX_GAIN_PIN, HIGH);  // 6 dB (Nhỏ)
    }
  }
}

// Low-level Hardware I2C0 ISR (Fixed slave address 0x75 to avoid multi-address rotation desync)
static void i2c0_irq_handler() {
  i2c_hw_t *hw = i2c_get_hw(i2c0);
  uint32_t status = hw->intr_stat;

  if (status & I2C_IC_INTR_STAT_R_RX_FULL_BITS) {
    lastI2cActivityMs = millis();
    uint8_t val = (uint8_t)(hw->data_cmd & 0xFF);
    volatile PCA95xx *chip = &chip75;

    if (chip->writeIdx == 0) {
      chip->currentReg = val;
      chip->writeIdx = 1;
      chip->readIdx = 0;
    } else {
      if (chip->currentReg == REG_CONFIG_PORT0) {
        if (chip->writeIdx == 1) chip->config = (chip->config & 0xFF00) | val;
        else if (chip->writeIdx == 2) chip->config = (chip->config & 0x00FF) | ((uint16_t)val << 8);
      } else if (chip->currentReg == REG_OUTPUT_PORT0) {
        if (chip->writeIdx == 1) chip->output = (chip->output & 0xFF00) | val;
        else if (chip->writeIdx == 2) chip->output = (chip->output & 0x00FF) | ((uint16_t)val << 8);
      } else if (chip->currentReg == REG_POLARITY_PORT0) {
        if (chip->writeIdx == 1) chip->polarity = (chip->polarity & 0xFF00) | val;
        else if (chip->writeIdx == 2) chip->polarity = (chip->polarity & 0x00FF) | ((uint16_t)val << 8);
      }
      chip->writeIdx++;
    }
  }

  if (status & I2C_IC_INTR_STAT_R_RD_REQ_BITS) {
    lastI2cActivityMs = millis();
    hw->clr_rd_req;

    volatile PCA95xx *chip = &chip75;
    uint16_t regVal = 0xFFFF;

    switch (chip->currentReg & ~1) {
      case REG_INPUT_PORT0:
        regVal = chip75.input ^ chip75.polarity;
        break;
      case REG_FS_INPUT_PORT0:
        regVal = chip74.input;
        break;
      case REG_OUTPUT_PORT0:
        regVal = chip->output;
        break;
      case REG_POLARITY_PORT0:
        regVal = chip->polarity;
        break;
      case REG_CONFIG_PORT0:
        regVal = chip->config;
        break;
      default:
        regVal = 0xFFFF;
        break;
    }

    uint8_t outByte;
    if (chip->readIdx == 0) {
      outByte = regVal & 0xFF;
      chip->readIdx = 1;
    } else {
      outByte = (regVal >> 8) & 0xFF;
      chip->readIdx = 0;
    }
    hw->data_cmd = outByte;
  }

  if (status & I2C_IC_INTR_STAT_R_STOP_DET_BITS) {
    hw->clr_stop_det;
    chip74.writeIdx = 0;
    chip74.readIdx = 0;
    chip75.writeIdx = 0;
    chip75.readIdx = 0;
  }
}

void init_rp2040_i2c_slave() {
  gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
  gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
  gpio_pull_up(SDA_PIN);
  gpio_pull_up(SCL_PIN);

  i2c_hw_t *hw = i2c_get_hw(i2c0);
  hw->enable = 0;
  hw->con = 0;
  hw->sar = activeSlaveAddr;

  hw->intr_mask = I2C_IC_INTR_MASK_M_RX_FULL_BITS | 
                  I2C_IC_INTR_MASK_M_RD_REQ_BITS  | 
                  I2C_IC_INTR_MASK_M_STOP_DET_BITS;

  hw->enable = 1;

  irq_set_exclusive_handler(I2C0_IRQ, i2c0_irq_handler);
  irq_set_enabled(I2C0_IRQ, true);
}

void setup_power() {
  // 1. NGAY LẬP TỨC CHỐT GIỮ MOSFET MỞ NGUỒN! (Kích Dương: HIGH = MỞ)
  pinMode(PIN_MOSFET_HOLD, OUTPUT);
  digitalWrite(PIN_MOSFET_HOLD, HIGH);

  // 2. Chân đọc nút nguồn ngoài vỏ (KÍCH DƯƠNG: cấu hình INPUT_PULLDOWN, khi bấm nút nối lên 3.3V)
  pinMode(PIN_BTN_READ, INPUT_PULLDOWN);

  // 3. Chân báo sang STM32 EdgeTX (PA4) - Mặc định LOW
  pinMode(PIN_TO_EDGETX_KEY, OUTPUT);
  digitalWrite(PIN_TO_EDGETX_KEY, LOW);

  // 4. Chân đọc trạng thái từ STM32 EdgeTX (PH12)
  pinMode(PIN_FROM_EDGETX_ON, INPUT_PULLDOWN);
}

void setup_switches() {
  pinMode(PIN_SW_SA_UP, INPUT_PULLUP);
  pinMode(PIN_SW_SA_DN, INPUT_PULLUP);
  pinMode(PIN_SW_SB_UP, INPUT_PULLUP);
  pinMode(PIN_SW_SB_DN, INPUT_PULLUP);
  pinMode(PIN_SW_SC_UP, INPUT_PULLUP);
  pinMode(PIN_SW_SC_DN, INPUT_PULLUP);
  pinMode(PIN_SW_SD_UP, INPUT_PULLUP);
  pinMode(PIN_SW_SD_DN, INPUT_PULLUP);
  pinMode(PIN_SW_SE_2P, INPUT_PULLUP);
  pinMode(PIN_SW_SF_MOM, INPUT_PULLUP);

  pinMode(PIN_SW1, INPUT_PULLUP);
  pinMode(PIN_SW2, INPUT_PULLUP);
  pinMode(PIN_SW3, INPUT_PULLUP);
  pinMode(PIN_SW4, INPUT_PULLUP);
  pinMode(PIN_SW5, INPUT_PULLUP);
  pinMode(PIN_SW6, INPUT_PULLUP);
}

void update_switch_states() {
  uint16_t s75 = 0xFFFF;
  if (digitalRead(PIN_SW_SA_UP) == LOW) s75 &= ~(1 << 13);
  if (digitalRead(PIN_SW_SA_DN) == LOW) s75 &= ~(1 << 12);
  if (digitalRead(PIN_SW_SB_UP) == LOW) s75 &= ~(1 << 11);
  if (digitalRead(PIN_SW_SB_DN) == LOW) s75 &= ~(1 << 10);
  if (digitalRead(PIN_SW_SC_UP) == LOW) s75 &= ~(1 << 9);
  if (digitalRead(PIN_SW_SC_DN) == LOW) s75 &= ~(1 << 8);
  if (digitalRead(PIN_SW_SD_UP) == LOW) s75 &= ~(1 << 7);
  if (digitalRead(PIN_SW_SD_DN) == LOW) s75 &= ~(1 << 6);
  if (digitalRead(PIN_SW_SE_2P) == LOW) s75 &= ~(1 << 15);
  if (digitalRead(PIN_SW_SF_MOM) == LOW) s75 &= ~(1 << 4);
  chip75.input = s75;

  uint16_t s74 = 0xFFFF;
  if (digitalRead(PIN_SW1) == LOW) s74 &= ~(1 << 0);
  if (digitalRead(PIN_SW2) == LOW) s74 &= ~(1 << 1);
  if (digitalRead(PIN_SW3) == LOW) s74 &= ~(1 << 2);
  if (digitalRead(PIN_SW4) == LOW) s74 &= ~(1 << 3);
  if (digitalRead(PIN_SW5) == LOW) s74 &= ~(1 << 4);
  if (digitalRead(PIN_SW6) == LOW) s74 &= ~(1 << 5);
  chip74.input = s74;
}

// Xử lý logic nguồn thông minh - KÍCH DƯƠNG (ACTIVE HIGH)
void handle_power_management() {
  unsigned long now = millis();

  // KÍCH DƯƠNG: Nút bấm đưa chân GP1 lên mức HIGH (3.3V)
  bool isPressed = (digitalRead(PIN_BTN_READ) == HIGH);

  switch (currentPwrState) {
    case PWR_NORMAL_RUNNING:
      if (isPressed) {
        if (!btnWasPressed) {
          btnWasPressed = true;
          btnPressStartTime = now;
        } else {
          // Nhấn giữ nút nguồn quá 2000ms (2 giây)
          if (now - btnPressStartTime >= 2000) {
            currentPwrState = PWR_SHUTDOWN_REQUESTED;
            shutdownStartTime = now;

            // Kéo chân GP29 (PA4) lên HIGH báo cho EdgeTX đếm ngược tắt máy và lưu SD
            digitalWrite(PIN_TO_EDGETX_KEY, HIGH);
          }
        }
      } else {
        btnWasPressed = false;
        digitalWrite(PIN_TO_EDGETX_KEY, LOW);
      }
      break;

    case PWR_SHUTDOWN_REQUESTED:
      // Chờ EdgeTX lưu xong: EdgeTX sẽ kéo chân PH12 (PIN_FROM_EDGETX_ON) về LOW
      // Hoặc hết timeout an toàn 5000ms
      if (digitalRead(PIN_FROM_EDGETX_ON) == LOW && (now - shutdownStartTime > 1000)) {
        currentPwrState = PWR_KILL_POWER;
      } else if (now - shutdownStartTime > 5000) {
        currentPwrState = PWR_KILL_POWER;
      }
      break;

    case PWR_KILL_POWER:
      // Tắt IC âm thanh trước
      digitalWrite(MAX_SD_PIN, LOW);

      // Hạ chân HOLD xuống LOW (0V) -> Cắt MOSFET ngắt toàn bộ điện
      digitalWrite(PIN_MOSFET_HOLD, LOW);
      while (1) {
        delay(100);
      }
      break;
  }
}

// Gửi xung nhấn phím ảo sang STM32H750 thông qua SWD (g_virtual_keys @ 0x24000128)
void send_virtual_key(uint32_t key_mask, const char* key_name, uint32_t hold_ms = 120) {
  if (swd.connect_and_enable_ahb_ap(0)) {
    swd.write_mem32(EDGETX_G_VIRTUAL_KEYS_ADDR, key_mask);
    delay(hold_ms);
    swd.write_mem32(EDGETX_G_VIRTUAL_KEYS_ADDR, 0x00000000UL);
    Serial.printf("[KEY] Sent %s (mask=0x%04X, %lums)\r\n",
                  key_name, (unsigned int)key_mask, (unsigned long)hold_ms);
  } else {
    Serial.println(F("[KEY] SWD connect failed!"));
  }
}

// Core 1: Chạy On-board SWD Debugger & USB Serial Console
void core1_entry() {
  swd.init();
  bool bootBtnWasPressed = false;
  unsigned long bootBtnPressTime = 0;

  while (1) {
    bool bootBtnPressed = (digitalRead(PIN_BOOTLOADER_BTN) == LOW);
    if (bootBtnPressed) {
      if (!bootBtnWasPressed) {
        bootBtnWasPressed = true;
        bootBtnPressTime = millis();
      } else if (bootBtnPressTime != 0 && (millis() - bootBtnPressTime >= 50)) {
        bootBtnPressTime = 0;
        swd.toggle_bootloader();
      }
    } else {
      bootBtnWasPressed = false;
      bootBtnPressTime = 0;
    }

    if (Serial.available()) {
      char c = Serial.read();
      if (c == 'r' || c == 'R') {
        Serial.println(F("[SWD] Probing STM32H750 via SWD (GP2=CLK/PA14, GP3=DIO/PA13)..."));
        uint32_t id = swd.read_idcode();
        if (id != 0xFFFFFFFF && id != 0) {
          Serial.printf("[SWD] SUCCESS! STM32 ARM Core DP-IDCODE: 0x%08X\r\n", (unsigned int)id);
        } else {
          Serial.println(F("[SWD] FAILED! Cannot communicate with STM32. Check wiring GP2->CLK, GP3->DIO, GND->GND."));
        }
      } else if (c == 'd' || c == 'D') {
        swd.dump_stm32_state();
      } else if (c == 'm' || c == 'M') {
        swd.inspect_memory(0x08000000, 4);
        swd.inspect_memory(0x2001FFF0, 4);
        swd.inspect_memory(0x90000000, 8);
        swd.inspect_memory(0x90138570, 8);
        swd.inspect_memory(0xC0000000, 4);
      } else if (c == 't' || c == 'T') {
        swd.inspect_memory(0x24000188, 6);
        swd.inspect_memory(0x240001C4, 2);
      } else if (c == '1') {
        send_virtual_key(EDGETX_KEY_SYS, "KEY_SYS");
      } else if (c == '2') {
        send_virtual_key(EDGETX_KEY_MODEL, "KEY_MODEL (MDL)");
      } else if (c == '3') {
        send_virtual_key(EDGETX_KEY_TELE, "KEY_TELE");
      } else if (c == '4') {
        send_virtual_key(EDGETX_KEY_PAGEUP, "KEY_PAGEUP (PAGE<)");
      } else if (c == '5') {
        send_virtual_key(EDGETX_KEY_PAGEDN, "KEY_PAGEDN (PAGE>)");
      } else if (c == '6' || c == 'k' || c == 'K') {
        send_virtual_key(EDGETX_KEY_ENTER, "KEY_ENTER");
      } else if (c == '7' || c == 'x' || c == 'X') {
        send_virtual_key(EDGETX_KEY_EXIT, "KEY_EXIT");
      } else if (c == 'z' || c == 'Z') {
        swd.reset_stm32();
      } else if (c == 'b' || c == 'B') {
        swd.boot_into_firmware();
      } else if (c == 'f' || c == 'F') {
        // Binary Flash Programming over Serial + SWD:
        // Wait for 4-byte total size (uint32_t LE), then unlock & erase Sector 0, send 'E',
        // then receive 32-byte chunks, program each chunk to 0x08000000 + offset, send 'K' per chunk!
        uint32_t total_len = 0;
        uint32_t t0 = millis();
        int got = 0;
        uint8_t *p_len = (uint8_t *)&total_len;
        while (got < 4 && (millis() - t0 < 3000)) {
          if (Serial.available()) {
            p_len[got++] = Serial.read();
          }
        }
        if (got < 4 || total_len == 0 || total_len > 131072) {
          Serial.println(F("ERR_LEN"));
        } else {
          if (!swd.flash_unlock_and_erase_sector0()) {
            Serial.println(F("ERR_ERASE"));
          } else {
            Serial.write('E'); // Ready for 32-byte chunks
            Serial.flush();
            uint32_t offset = 0;
            bool ok = true;
            while (offset < total_len) {
              uint32_t words8[8];
              memset(words8, 0xFF, sizeof(words8));
              uint8_t *buf = (uint8_t *)words8;
              int chunk_got = 0;
              uint32_t tc = millis();
              while (chunk_got < 32 && (millis() - tc < 3000)) {
                if (Serial.available()) {
                  buf[chunk_got++] = Serial.read();
                }
              }
              if (chunk_got < 32) {
                ok = false;
                break;
              }
              if (!swd.flash_write_32bytes(0x08000000UL + offset, words8)) {
                ok = false;
                break;
              }
              offset += 32;
              Serial.write('K');
              Serial.flush();
            }
            swd.flash_finish_and_lock();
            if (ok) {
              Serial.println(F("\r\n[SWD-FLASH] SUCCESS! Bootloader flashed & verified. Resetting into UF2 Bootloader..."));
              swd.reset_stm32();
            } else {
              Serial.println(F("\r\n[SWD-FLASH] FAILED during chunk programming!"));
            }
          }
        }
      } else if (c == 'h' || c == 'H') {
        Serial.println(F("--- RP2040 On-board Debugger & Key Commands ---"));
        Serial.println(F("  '1': KEY_SYS     | '2': KEY_MODEL (MDL) | '3': KEY_TELE"));
        Serial.println(F("  '4': KEY_PAGEUP  | '5': KEY_PAGEDN      | '6'/'k': KEY_ENTER | '7'/'x': KEY_EXIT"));
        Serial.println(F("  'r': Probe STM32 SWD Target (Read IDCODE on GP2=CLK, GP3=DIO)"));
        Serial.println(F("  'd': Dump STM32 Cortex-M7 Registers (PC, LR, SP, CFSR, HFSR, Stack)"));
        Serial.println(F("  'b': Boot into EdgeTX Firmware | 'z': Reboot into UF2 Bootloader"));
        Serial.println(F("  's': Print status of EdgeTX power and switches (0x75 / 0x74)"));
      } else if (c == 's' || c == 'S') {
        Serial.printf("[STATUS] EdgeTX_ON(PH12): %d | BTN(GP1): %d | PwrState: %d | SW(0x75): 0x%04X | FS(0x74): 0x%04X\r\n",
                      digitalRead(PIN_FROM_EDGETX_ON), digitalRead(PIN_BTN_READ), (int)currentPwrState,
                      (unsigned int)chip75.input, (unsigned int)chip74.input);
      }
    }
    delay(10);
  }
}

void setup() {
  setup_power();

  Serial.begin(115200);

  initChip(chip74);
  initChip(chip75);

  tas.page = 0;
  tas.reg = 0;
  tas.writeIdx = 0;
  tas.spk_vol = 40;
  tas.hp_vol = 20;

  pinMode(MAX_SD_PIN, OUTPUT);
  digitalWrite(MAX_SD_PIN, HIGH);
  pinMode(MAX_GAIN_PIN, INPUT);
  pinMode(PIN_BOOTLOADER_BTN, INPUT_PULLUP);

  setup_switches();
  init_rp2040_i2c_slave();

  // Re-ensure GP2/GP3 belong to SWD on Core 1 (not overridden by setup_switches)
  swd.init();

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  pinMode(PIN_RGB_LED, OUTPUT);
  digitalWrite(PIN_RGB_LED, LOW);
  ws2812_set_rgb(45, 30, 0); // Vàng: Đang mở nguồn

  multicore_launch_core1(core1_entry);
}

void loop() {
  handle_power_management();
  update_switch_states();
  update_max98357a_volume();
  update_rgb_status();
  delay(5);
}
