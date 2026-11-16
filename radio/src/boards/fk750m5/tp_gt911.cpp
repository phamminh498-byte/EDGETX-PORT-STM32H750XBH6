/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "hal/gpio.h"
#include "hal/i2c_driver.h"
#include "stm32_gpio.h"
#include "stm32_hal_ll.h"
#include "stm32_hal.h"
#include "stm32_i2c_driver.h"
#include "stm32_gpio_driver.h"
#include "stm32_exti_driver.h"

#include "hal.h"
#include "timers_driver.h"
#include "tp_gt911.h"
#include "delays_driver.h"

#include "os/sleep.h"
#include "edgetx_types.h"
#include "debug.h"

#include <stdlib.h>
#include <string.h>

#define TP_GT911_ID "911"
#define TP_GT9147_ID "9147"
#define TP_GT9271_ID "9271"

// FanKe FK750M5-XBH6 40-pin FPC LCD2 Touch Software I2C pins:
// Pin 39: PG3 (TOUCH_SCLK, 4.7k pull-up R24)
// Pin 40: PG7 (TOUCH_SDA,  4.7k pull-up R23)
// Pin 37: PI11 (TOUCH_INT)
// Pin 38: PI10 (TOUCH_RST)
#define TOUCH_SW_SCL_GPIO GPIO_PIN(GPIOG, 3)
#define TOUCH_SW_SDA_GPIO GPIO_PIN(GPIOG, 7)

bool touchGT911Flag = false;
volatile static bool touchEventOccured = false;
struct TouchData touchData;
uint16_t touchGT911fwver = 0;
uint32_t touchGT911hiccups = 0;

// Diagnostic state placed in regular variable for SWD inspection
volatile uint32_t g_touch_diag_status = 0; // [31:24]=chip_type(1=GT911,2=FT5x06), [23:16]=i2c_addr, [15:8]=last_state, [7:0]=init_ok
volatile uint32_t g_touch_diag_xy = 0;     // [31:16]=last_y, [15:0]=last_x
volatile uint32_t g_touch_diag_pid = 0;    // Product ID 4 bytes

static uint8_t s_touch_i2c_addr = GT911_I2C_ADDR; // 0x14 or 0x5D (or 0x38 for FT5x06)
static bool s_is_ft5x06 = false;

static tmr10ms_t downTime = 0;
static tmr10ms_t tapTime = 0;
static short tapCount = 0;
static uint32_t lastPollTick = 0;

static TouchState internalTouchState = {};

static void _gt911_exti_isr(void)
{
  touchEventOccured = true;
}

// --- Software I2C (Bit-Bang Open-Drain) on PG3 (SCL) & PG7 (SDA) ---
static inline void sw_i2c_delay(void)
{
  delay_us(2); // ~200 kHz I2C clock
}

static inline void sw_scl_high(void) { gpio_set(TOUCH_SW_SCL_GPIO); }
static inline void sw_scl_low(void)  { gpio_clear(TOUCH_SW_SCL_GPIO); }
static inline void sw_sda_high(void) { gpio_set(TOUCH_SW_SDA_GPIO); }
static inline void sw_sda_low(void)  { gpio_clear(TOUCH_SW_SDA_GPIO); }
static inline int  sw_sda_read(void) { return gpio_read(TOUCH_SW_SDA_GPIO); }

static void sw_i2c_init_pins(void)
{
  gpio_init(TOUCH_SW_SCL_GPIO, GPIO_OD_PU, GPIO_PIN_SPEED_HIGH);
  gpio_init(TOUCH_SW_SDA_GPIO, GPIO_OD_PU, GPIO_PIN_SPEED_HIGH);
  sw_scl_high();
  sw_sda_high();
  delay_us(10);
}

static void sw_i2c_start(void)
{
  sw_sda_high();
  sw_scl_high();
  sw_i2c_delay();
  sw_sda_low();
  sw_i2c_delay();
  sw_scl_low();
  sw_i2c_delay();
}

static void sw_i2c_stop(void)
{
  sw_scl_low();
  sw_sda_low();
  sw_i2c_delay();
  sw_scl_high();
  sw_i2c_delay();
  sw_sda_high();
  sw_i2c_delay();
}

static bool sw_i2c_write_byte(uint8_t data)
{
  for (int i = 0; i < 8; i++) {
    if (data & 0x80)
      sw_sda_high();
    else
      sw_sda_low();
    data <<= 1;
    sw_i2c_delay();
    sw_scl_high();
    sw_i2c_delay();
    sw_scl_low();
  }
  // Read ACK bit
  sw_sda_high();
  sw_i2c_delay();
  sw_scl_high();
  sw_i2c_delay();
  bool ack = (sw_sda_read() == 0);
  sw_scl_low();
  sw_i2c_delay();
  return ack;
}

static uint8_t sw_i2c_read_byte(bool send_ack)
{
  uint8_t data = 0;
  sw_sda_high();
  for (int i = 0; i < 8; i++) {
    data <<= 1;
    sw_i2c_delay();
    sw_scl_high();
    sw_i2c_delay();
    if (sw_sda_read()) data |= 1;
    sw_scl_low();
  }
  if (send_ack)
    sw_sda_low();
  else
    sw_sda_high();
  sw_i2c_delay();
  sw_scl_high();
  sw_i2c_delay();
  sw_scl_low();
  sw_sda_high();
  sw_i2c_delay();
  return data;
}

static bool sw_i2c_probe(uint8_t addr7)
{
  sw_i2c_start();
  bool ack = sw_i2c_write_byte((addr7 << 1) | 0);
  sw_i2c_stop();
  return ack;
}

void I2C_Init_Radio(void)
{
  sw_i2c_init_pins();
}

bool I2C_GT911_WriteRegister(uint16_t reg, uint8_t *buf, uint8_t len)
{
  sw_i2c_start();
  if (!sw_i2c_write_byte((s_touch_i2c_addr << 1) | 0)) {
    sw_i2c_stop();
    return false;
  }
  if (!sw_i2c_write_byte((uint8_t)(reg >> 8))) {
    sw_i2c_stop();
    return false;
  }
  if (!sw_i2c_write_byte((uint8_t)(reg & 0xFF))) {
    sw_i2c_stop();
    return false;
  }
  for (uint8_t i = 0; i < len; i++) {
    if (!sw_i2c_write_byte(buf[i])) {
      sw_i2c_stop();
      return false;
    }
  }
  sw_i2c_stop();
  return true;
}

bool I2C_GT911_ReadRegister(uint16_t reg, uint8_t *buf, uint8_t len)
{
  sw_i2c_start();
  if (!sw_i2c_write_byte((s_touch_i2c_addr << 1) | 0)) {
    sw_i2c_stop();
    return false;
  }
  if (!sw_i2c_write_byte((uint8_t)(reg >> 8))) {
    sw_i2c_stop();
    return false;
  }
  if (!sw_i2c_write_byte((uint8_t)(reg & 0xFF))) {
    sw_i2c_stop();
    return false;
  }
  sw_i2c_stop();

  sw_i2c_start();
  if (!sw_i2c_write_byte((s_touch_i2c_addr << 1) | 1)) {
    sw_i2c_stop();
    return false;
  }
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = sw_i2c_read_byte(i + 1 < len);
  }
  sw_i2c_stop();
  return true;
}

// FT5x06 8-bit register read helper (for 4.3" panels using FT5426/FT5x06 @ 0x38)
static bool I2C_FT5x06_ReadRegister(uint8_t reg, uint8_t *buf, uint8_t len)
{
  sw_i2c_start();
  if (!sw_i2c_write_byte((s_touch_i2c_addr << 1) | 0)) {
    sw_i2c_stop();
    return false;
  }
  if (!sw_i2c_write_byte(reg)) {
    sw_i2c_stop();
    return false;
  }
  sw_i2c_start();
  if (!sw_i2c_write_byte((s_touch_i2c_addr << 1) | 1)) {
    sw_i2c_stop();
    return false;
  }
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = sw_i2c_read_byte(i + 1 < len);
  }
  sw_i2c_stop();
  return true;
}

void touchPanelDeInit(void)
{
  gpio_int_disable(TOUCH_INT_GPIO);
  touchGT911Flag = false;
}

uint8_t tp_gt911_cfgVer = GT911_CFG_NUMBER;

bool touchPanelInit(void)
{
  uint8_t tmp[5] = {0};

  if (touchGT911Flag) {
    gpio_init_int(TOUCH_INT_GPIO, GPIO_IN_PU, GPIO_BOTH, _gt911_exti_isr);
    return true;
  }

  TRACE("Touchpanel init start (SW I2C PG3/PG7)...");

  gpio_init(TOUCH_RST_GPIO, GPIO_OUT, GPIO_PIN_SPEED_LOW);
  gpio_init(TOUCH_INT_GPIO, GPIO_OUT, GPIO_PIN_SPEED_LOW);
  I2C_Init_Radio();

  // Reset sequence to select GT911 I2C address 0x14 (INT HIGH during RST rising edge)
  gpio_clear(TOUCH_RST_GPIO);
  gpio_set(TOUCH_INT_GPIO);
  delay_ms(10);

  gpio_set(TOUCH_RST_GPIO);
  delay_ms(10);

  gpio_clear(TOUCH_INT_GPIO);
  delay_ms(55);

  gpio_init(TOUCH_INT_GPIO, GPIO_IN_PU, GPIO_PIN_SPEED_LOW);
  delay_ms(50);

  // Probe 0x14 and 0x5D for GT911 / GT9147
  const uint8_t gt_addrs[2] = { 0x14, 0x5D };
  for (int i = 0; i < 2; i++) {
    s_touch_i2c_addr = gt_addrs[i];
    if (sw_i2c_probe(s_touch_i2c_addr)) {
      memset(tmp, 0, sizeof(tmp));
      if (I2C_GT911_ReadRegister(GT911_PRODUCT_ID_REG, tmp, 4)) {
        g_touch_diag_pid = ((uint32_t)tmp[3] << 24) | ((uint32_t)tmp[2] << 16) | ((uint32_t)tmp[1] << 8) | tmp[0];
        if (strncmp((char *)tmp, TP_GT911_ID, 3) == 0 ||
            strncmp((char *)tmp, TP_GT9147_ID, 4) == 0 ||
            strncmp((char *)tmp, TP_GT9271_ID, 4) == 0 ||
            (tmp[0] == '9')) {
          s_is_ft5x06 = false;
          tmp[0] = 0x02;
          I2C_GT911_WriteRegister(GT911_COMMAND_REG, tmp, 1);
          I2C_GT911_ReadRegister(GT911_CONFIG_REG, tmp, 1);
          tp_gt911_cfgVer = tmp[0];

          if (I2C_GT911_ReadRegister(GT911_FIRMWARE_VERSION_REG, tmp, 2)) {
            touchGT911fwver = (tmp[1] << 8) + tmp[0];
          }
          delay_ms(10);
          tmp[0] = 0x00;
          I2C_GT911_WriteRegister(GT911_COMMAND_REG, tmp, 1);

          touchGT911Flag = true;
          g_touch_diag_status = (1UL << 24) | ((uint32_t)s_touch_i2c_addr << 16) | 0x01;
          gpio_init_int(TOUCH_INT_GPIO, GPIO_IN_PU, GPIO_BOTH, _gt911_exti_isr);
          return true;
        }
      }
    }
  }

  // Also check FT5x06 / FT5426 at 0x38
  if (sw_i2c_probe(0x38)) {
    s_touch_i2c_addr = 0x38;
    s_is_ft5x06 = true;
    touchGT911Flag = true;
    g_touch_diag_status = (2UL << 24) | (0x38UL << 16) | 0x01;
    gpio_init_int(TOUCH_INT_GPIO, GPIO_IN_PU, GPIO_BOTH, _gt911_exti_isr);
    return true;
  }

  g_touch_diag_status = 0xEE; // Not found
  TRACE("GT911 chip NOT FOUND");
  return false;
}

bool I2C_ReInit(void)
{
  touchPanelDeInit();
  return touchPanelInit();
}

static void _process_touch_points(uint8_t pointsCount, uint16_t raw_x, uint16_t raw_y)
{
  uint32_t now = timersGetMsTick();
  internalTouchState.tapCount = 0;

  if (pointsCount > 0 && pointsCount <= GT911_MAX_TP) {
    g_touch_diag_xy = ((uint32_t)raw_y << 16) | raw_x;
    if (internalTouchState.event == TE_NONE ||
        internalTouchState.event == TE_UP ||
        internalTouchState.event == TE_SLIDE_END) {
      internalTouchState.event = TE_DOWN;
      internalTouchState.startX = internalTouchState.x = raw_x;
      internalTouchState.startY = internalTouchState.y = raw_y;
      downTime = now;
    } else {
      internalTouchState.deltaX = raw_x - internalTouchState.x;
      internalTouchState.deltaY = raw_y - internalTouchState.y;
      if (internalTouchState.event == TE_SLIDE ||
          abs(internalTouchState.deltaX) >= SLIDE_RANGE ||
          abs(internalTouchState.deltaY) >= SLIDE_RANGE) {
        internalTouchState.event = TE_SLIDE;
        internalTouchState.x = raw_x;
        internalTouchState.y = raw_y;
      }
    }
  } else {
    if (internalTouchState.event == TE_SLIDE) {
      internalTouchState.event = TE_SLIDE_END;
    } else if (internalTouchState.event == TE_DOWN) {
      internalTouchState.event = TE_UP;
      if (now - downTime <= GT911_TAP_TIME) {
        if (now - tapTime > GT911_TAP_TIME)
          tapCount = 1;
        else
          tapCount++;
        internalTouchState.tapCount = tapCount;
        tapTime = now;
      }
    } else {
      internalTouchState.event = TE_NONE;
    }
  }
}

struct TouchState touchPanelRead()
{
  if (!touchGT911Flag) return internalTouchState;

  touchEventOccured = false;

  if (s_is_ft5x06) {
    uint8_t buf[7] = {0};
    if (I2C_FT5x06_ReadRegister(0x02, buf, 5)) {
      uint8_t pointsCount = buf[0] & 0x0F;
      uint16_t x = ((uint16_t)(buf[1] & 0x0F) << 8) | buf[2];
      uint16_t y = ((uint16_t)(buf[3] & 0x0F) << 8) | buf[4];
      _process_touch_points(pointsCount, x, y);
    }
    return internalTouchState;
  }

  uint8_t state = 0;
  if (!I2C_GT911_ReadRegister(GT911_READ_XY_REG, &state, 1)) {
    touchGT911hiccups++;
    return internalTouchState;
  }

  g_touch_diag_status = (g_touch_diag_status & 0xFFFF00FFUL) | ((uint32_t)state << 8);

  internalTouchState.deltaX = 0;
  internalTouchState.deltaY = 0;

  if (state & 0x80u) {
    uint8_t pointsCount = (state & 0x0Fu);
    if (pointsCount > 0 && pointsCount <= GT911_MAX_TP) {
      if (!I2C_GT911_ReadRegister(GT911_READ_XY_REG + 1, touchData.data,
                                  pointsCount * sizeof(TouchPoint))) {
        touchGT911hiccups++;
        return internalTouchState;
      }
      _process_touch_points(pointsCount, touchData.points[0].x, touchData.points[0].y);
    } else {
      _process_touch_points(0, internalTouchState.x, internalTouchState.y);
    }

    uint8_t zero = 0;
    I2C_GT911_WriteRegister(GT911_READ_XY_REG, &zero, 1);
  } else if (internalTouchState.event == TE_DOWN || internalTouchState.event == TE_SLIDE) {
    // Keep state or transition cleanly on next ready frame
  }

  return internalTouchState;
}

bool touchPanelEventOccured()
{
  if (!touchGT911Flag) return false;
  if (touchEventOccured) return true;
  // Fallback periodic poll every 15ms so touch works even if INT pin pulse is missed
  uint32_t now = timersGetMsTick();
  if (now - lastPollTick >= 15) {
    lastPollTick = now;
    return true;
  }
  return false;
}

TouchState getInternalTouchState()
{
  return internalTouchState;
}
