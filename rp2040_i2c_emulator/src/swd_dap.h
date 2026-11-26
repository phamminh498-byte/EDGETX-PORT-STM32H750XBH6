#pragma once
#include <Arduino.h>
#include <hardware/gpio.h>

// Chân SWD kết nối từ RP2040 sang STM32H750 (Header P1)
#define SWCLK_PIN 2   // GP2 -> Nối chân CLK (PA14) trên Header P1 của FanKe STM32H750
#define SWDIO_PIN 3   // GP3 -> Nối chân DIO (PA13) trên Header P1 của FanKe STM32H750

class SWD_BitBang {
public:
  void init() {
    gpio_init(SWCLK_PIN);
    gpio_set_dir(SWCLK_PIN, GPIO_OUT);
    gpio_put(SWCLK_PIN, 0);

    gpio_init(SWDIO_PIN);
    gpio_set_dir(SWDIO_PIN, GPIO_IN);
    gpio_pull_up(SWDIO_PIN);
  }

  inline void clock_delay() {
    // Độ trễ ~1us cho xung clock SWD ổn định qua dây cắm jumper (~400-500kHz)
    delayMicroseconds(1);
  }

  void clock_cycle() {
    gpio_put(SWCLK_PIN, 0);
    clock_delay();
    gpio_put(SWCLK_PIN, 1);
    clock_delay();
    gpio_put(SWCLK_PIN, 0);
  }

  void write_bit(bool bit) {
    gpio_set_dir(SWDIO_PIN, GPIO_OUT);
    gpio_put(SWDIO_PIN, bit ? 1 : 0);
    gpio_put(SWCLK_PIN, 0);
    clock_delay();
    gpio_put(SWCLK_PIN, 1);
    clock_delay();
    gpio_put(SWCLK_PIN, 0);
  }

  bool read_bit() {
    gpio_set_dir(SWDIO_PIN, GPIO_IN);
    gpio_put(SWCLK_PIN, 0);
    clock_delay();
    bool val = gpio_get(SWDIO_PIN);
    gpio_put(SWCLK_PIN, 1);
    clock_delay();
    gpio_put(SWCLK_PIN, 0);
    return val;
  }

  void line_reset() {
    gpio_set_dir(SWDIO_PIN, GPIO_OUT);
    gpio_put(SWDIO_PIN, 1);
    for (int i = 0; i < 56; i++) {
      clock_cycle();
    }
  }

  void idle_cycles(int count = 8) {
    gpio_set_dir(SWDIO_PIN, GPIO_OUT);
    gpio_put(SWDIO_PIN, 0);
    for (int i = 0; i < count; i++) {
      clock_cycle();
    }
  }

  void jtag_to_swd() {
    line_reset();
    // Chuỗi chuyển mạch chuẩn ARM JTAG-to-SWD: 0xE79E (16 bits LSB first)
    uint16_t seq = 0xE79E;
    for (int i = 0; i < 16; i++) {
      write_bit(seq & 1);
      seq >>= 1;
    }
    line_reset();
    idle_cycles(8);
  }

  static uint8_t calc_parity32(uint32_t v) {
    v ^= v >> 16;
    v ^= v >> 8;
    v ^= v >> 4;
    v &= 0xF;
    return (0x6996 >> v) & 1;
  }

  // Giao dịch đọc/ghi thanh ghi SWD cơ bản (APnDP: 0=DP, 1=AP; RnW: 0=Write, 1=Read; addr: A[3:2] = 0..3)
  uint8_t transfer(bool apndp, bool rnw, uint8_t addr23, uint32_t *data) {
    uint8_t a2 = (addr23 >> 0) & 1;
    uint8_t a3 = (addr23 >> 1) & 1;
    uint8_t parity = (apndp ? 1 : 0) ^ (rnw ? 1 : 0) ^ a2 ^ a3;

    // Packet Request (8 bits LSB first):
    // Bit 0: Start (1)
    // Bit 1: APnDP
    // Bit 2: RnW
    // Bit 3: A[2]
    // Bit 4: A[3]
    // Bit 5: Parity
    // Bit 6: Stop (0)
    // Bit 7: Park (1)
    uint8_t req = (1 << 0) |
                  ((apndp ? 1 : 0) << 1) |
                  ((rnw ? 1 : 0) << 2) |
                  (a2 << 3) |
                  (a3 << 4) |
                  (parity << 5) |
                  (0 << 6) |
                  (1 << 7);

    for (int i = 0; i < 8; i++) {
      write_bit((req >> i) & 1);
    }

    // Turnaround cycle (Host -> Target)
    gpio_set_dir(SWDIO_PIN, GPIO_IN);
    clock_cycle();

    // Đọc ACK (3 bits LSB first)
    uint8_t ack = 0;
    for (int i = 0; i < 3; i++) {
      if (read_bit()) ack |= (1 << i);
    }

    if (ack != 1) { // 1 = OK (001b)
      // On WAIT/FAULT, target does NOT drive data phase; still 1 turnaround cycle back to Host
      clock_cycle();
      idle_cycles(8);
      return ack;
    }

    if (rnw) {
      // Read 32-bit data (LSB first)
      uint32_t val = 0;
      for (int i = 0; i < 32; i++) {
        if (read_bit()) val |= (1UL << i);
      }
      bool rx_parity = read_bit();
      (void)rx_parity;
      // Turnaround cycle (Target -> Host)
      clock_cycle();
      idle_cycles(8);
      if (data) *data = val;
    } else {
      // Turnaround cycle (Target -> Host): 1 clock cycle while SWDIO is Hi-Z
      clock_cycle();
      uint32_t val = data ? *data : 0;
      for (int i = 0; i < 32; i++) {
        write_bit((val >> i) & 1);
      }
      write_bit(calc_parity32(val));
      idle_cycles(8);
    }
    return ack;
  }

  bool dp_read(uint8_t addr_offset, uint32_t *val) {
    return transfer(false, true, (addr_offset >> 2) & 3, val) == 1;
  }

  bool dp_write(uint8_t addr_offset, uint32_t val) {
    return transfer(false, false, (addr_offset >> 2) & 3, &val) == 1;
  }

  bool ap_write(uint8_t addr_offset, uint32_t val) {
    for (int retry = 0; retry < 20; retry++) {
      uint8_t ack = transfer(true, false, (addr_offset >> 2) & 3, &val);
      if (ack == 1) return true;
      if (ack == 4) { // FAULT: clear sticky error in DP ABORT (0x00)
        dp_write(0x00, 0x0000001E);
        return false;
      }
      if (ack != 2) break; // 2 = WAIT
      delayMicroseconds(50);
    }
    return false;
  }

  bool ap_read(uint8_t addr_offset, uint32_t *val) {
    uint32_t dummy = 0;
    // AP read is posted: first read initiates, RDBUFF (DP 0x0C) returns result
    for (int retry = 0; retry < 20; retry++) {
      uint8_t ack = transfer(true, true, (addr_offset >> 2) & 3, &dummy);
      if (ack == 1) break;
      if (ack == 4) { // FAULT: clear sticky error in DP ABORT (0x00)
        dp_write(0x00, 0x0000001E);
        return false;
      }
      if (ack != 2) return false;
      delayMicroseconds(50);
    }
    // Wait for RDBUFF (DP 0x0C) in case AXI/QSPI/SDRAM bus takes a few cycles
    for (int retry = 0; retry < 20; retry++) {
      uint8_t ack = transfer(false, true, (0x0C >> 2) & 3, val);
      if (ack == 1) return true;
      if (ack == 4) {
        dp_write(0x00, 0x0000001E);
        return false;
      }
      if (ack != 2) return false;
      delayMicroseconds(50);
    }
    return false;
  }

  uint32_t read_idcode() {
    jtag_to_swd();
    uint32_t id = 0xFFFFFFFF;
    if (!dp_read(0x00, &id)) return 0xFFFFFFFF;
    return id;
  }

  // Khởi tạo Debug Port & AHB-AP (Trên STM32H750: AP 0 = D1 AHB-AP Cortex-M7, AP 1 = D3 AHB-AP, AP 2 = APB-AP)
  bool connect_and_enable_ahb_ap(uint8_t apsel = 0) {
    uint32_t id = read_idcode();
    if (id == 0xFFFFFFFF || id == 0) return false;

    // Clear sticky errors in DP ABORT (0x00)
    dp_write(0x00, 0x0000001E);

    // Select AP 0, Bank 0 in DP SELECT (0x08) BEFORE reading/writing DP CTRL/STAT (0x04)!
    dp_write(0x08, 0x00000000);

    // Power up Debug & System domains in DP CTRL/STAT (0x04): CSYSPWRUPREQ | CDBGPWRUPREQ
    dp_write(0x04, 0x50000000);
    for (int i = 0; i < 50; i++) {
      uint32_t stat = 0;
      if (dp_read(0x04, &stat) && ((stat & 0xA0000000) == 0xA0000000)) {
        break;
      }
      delayMicroseconds(100);
    }

    // Select target AP (apsel << 24), Bank 0 in DP SELECT (0x08)
    dp_write(0x08, ((uint32_t)apsel << 24));

    // Read current CSW (AP 0x00), preserve hardware default Prot bits, set Size=32-bit (010b)
    uint32_t csw = 0;
    ap_read(0x00, &csw);
    csw = (csw & ~0x37UL) | 0x02UL;
    ap_write(0x00, csw);
    return true;
  }

  void scan_aps() {
    uint32_t id = read_idcode();
    Serial.printf("[SWD] DP-IDCODE: 0x%08X\r\n", (unsigned int)id);
    dp_write(0x00, 0x0000001E);
    dp_write(0x08, 0x00000000);
    dp_write(0x04, 0x50000000);
    delayMicroseconds(500);
    uint32_t stat = 0;
    dp_read(0x04, &stat);
    Serial.printf("[SWD] DP-CTRL/STAT: 0x%08X\r\n", (unsigned int)stat);
    for (uint8_t ap = 0; ap < 4; ap++) {
      dp_write(0x00, 0x0000001E);
      // IDR is at offset 0xFC (Bank 0xF, reg 0xC -> A[3:2]=3)
      dp_write(0x08, ((uint32_t)ap << 24) | 0xF0);
      uint32_t idr = 0;
      bool ok = ap_read(0x0C, &idr);
      Serial.printf("  AP[%u] IDR = 0x%08X (%s)\r\n", ap, (unsigned int)idr, ok ? "OK" : "ERR");
    }
    dp_write(0x00, 0x0000001E);
    dp_write(0x08, 0x00000000); // Restore AP 0, Bank 0
  }

  bool read_mem32(uint32_t addr, uint32_t *val) {
    // Write TAR (AP 0x04)
    if (!ap_write(0x04, addr)) return false;
    // Read DRW (AP 0x0C)
    return ap_read(0x0C, val);
  }

  bool write_mem32(uint32_t addr, uint32_t val) {
    // Write TAR (AP 0x04)
    if (!ap_write(0x04, addr)) return false;
    // Write DRW (AP 0x0C)
    return ap_write(0x0C, val);
  }

  // Đọc thanh ghi lõi Cortex-M7 (reg_id: 0..12=R0..R12, 13=SP, 14=LR, 15=PC, 16=xPSR)
  bool read_core_reg(uint8_t reg_id, uint32_t *val) {
    // DHCSR = 0xE000EDF0, DCRSR = 0xE000EDF4, DCRDR = 0xE000EDF8
    // Write reg_id (Read) to DCRSR
    if (!write_mem32(0xE000EDF4, (uint32_t)reg_id)) return false;
    // Wait for S_REGRDY (bit 16) in DHCSR
    for (int i = 0; i < 20; i++) {
      uint32_t dhcsr = 0;
      if (read_mem32(0xE000EDF0, &dhcsr) && (dhcsr & (1UL << 16))) {
        return read_mem32(0xE000EDF8, val);
      }
    }
    return false;
  }

  void dump_stm32_state() {
    Serial.println(F("\r\n================ STM32H750 SWD DIAGNOSTIC DUMP ================"));
    scan_aps();
    if (!connect_and_enable_ahb_ap(0)) {
      Serial.println(F("[SWD] FAILED to connect! Check GP2->CLK(PA14), GP3->DIO(PA13), GND->GND."));
      return;
    }
    uint32_t id = 0;
    dp_read(0x00, &id);
    Serial.printf("[SWD] Connected! DP-IDCODE = 0x%08X\r\n", (unsigned int)id);

    // Read DHCSR (0xE000EDF0)
    uint32_t dhcsr = 0;
    read_mem32(0xE000EDF0, &dhcsr);
    bool was_halted = (dhcsr & (1UL << 17)) != 0;

    // Halt CPU temporarily to read PC/LR/SP accurately: C_DEBUGEN | C_HALT | DBGKEY(0xA05F0000)
    write_mem32(0xE000EDF0, 0xA05F0003);
    delayMicroseconds(200);

    uint32_t pc = 0, lr = 0, sp = 0, xpsr = 0, r0 = 0, r1 = 0, r2 = 0, r3 = 0;
    read_core_reg(15, &pc);
    read_core_reg(14, &lr);
    read_core_reg(13, &sp);
    read_core_reg(16, &xpsr);
    read_core_reg(0, &r0);
    read_core_reg(1, &r1);
    read_core_reg(2, &r2);
    read_core_reg(3, &r3);

    uint32_t vtor = 0, cfsr = 0, hfsr = 0, mmfar = 0, bfar = 0, icsr = 0;
    read_mem32(0xE000ED08, &vtor);  // SCB->VTOR
    read_mem32(0xE000ED28, &cfsr);  // SCB->CFSR
    read_mem32(0xE000ED2C, &hfsr);  // SCB->HFSR
    read_mem32(0xE000ED34, &mmfar); // SCB->MMFAR
    read_mem32(0xE000ED38, &bfar);  // SCB->BFAR
    read_mem32(0xE000ED04, &icsr);  // SCB->ICSR

    Serial.printf("  PC    = 0x%08X  |  LR    = 0x%08X\r\n", (unsigned int)pc, (unsigned int)lr);
    Serial.printf("  SP    = 0x%08X  |  xPSR  = 0x%08X (IRQ#: %u)\r\n",
                  (unsigned int)sp, (unsigned int)xpsr, (unsigned int)(xpsr & 0x1FF));
    Serial.printf("  R0    = 0x%08X  |  R1    = 0x%08X\r\n", (unsigned int)r0, (unsigned int)r1);
    Serial.printf("  R2    = 0x%08X  |  R3    = 0x%08X\r\n", (unsigned int)r2, (unsigned int)r3);
    Serial.printf("  VTOR  = 0x%08X  |  ICSR  = 0x%08X\r\n", (unsigned int)vtor, (unsigned int)icsr);
    Serial.printf("  CFSR  = 0x%08X  |  HFSR  = 0x%08X\r\n", (unsigned int)cfsr, (unsigned int)hfsr);
    Serial.printf("  MMFAR = 0x%08X  |  BFAR  = 0x%08X\r\n", (unsigned int)mmfar, (unsigned int)bfar);

    // Nếu SP hợp lệ trong DTCMRAM (0x20000000..0x20020000), đọc 8 words trên đỉnh Stack
    if (sp >= 0x20000000 && sp <= 0x2001FFE0) {
      Serial.println(F("  --- Stack Frame [SP..SP+28] ---"));
      for (int i = 0; i < 8; i++) {
        uint32_t w = 0;
        read_mem32(sp + i * 4, &w);
        Serial.printf("    [SP+%02d] (0x%08X) = 0x%08X\r\n", i * 4, (unsigned int)(sp + i * 4), (unsigned int)w);
      }
    }

    // Resume CPU if it wasn't halted before
    if (!was_halted) {
      write_mem32(0xE000EDF0, 0xA05F0001);
    }
    Serial.println(F("===============================================================\r\n"));
  }

  void inspect_memory(uint32_t addr, int count = 8) {
    if (!connect_and_enable_ahb_ap()) {
      Serial.println(F("[SWD] FAILED to connect!"));
      return;
    }
    Serial.printf("[SWD] Memory @ 0x%08X:\r\n", (unsigned int)addr);
    for (int i = 0; i < count; i++) {
      uint32_t w = 0;
      bool ok = read_mem32(addr + i * 4, &w);
      Serial.printf("  [0x%08X] = 0x%08X %s\r\n", (unsigned int)(addr + i * 4), (unsigned int)w, ok ? "" : "(ERR)");
    }
  }

  void reset_stm32() {
    if (!connect_and_enable_ahb_ap(0)) {
      Serial.println(F("[SWD] FAILED to connect!"));
      return;
    }
    // Set DEMCR (0xE000EDFC) VC_CORERESET = 0
    write_mem32(0xE000EDFC, 0x01000000);
    // Halt CPU first, set reboot_buffer (0x2001FFFC) = 0x55463200 ("UF2\0") to enter UF2 Bootloader
    write_mem32(0xE000EDF0, 0xA05F0003);
    delayMicroseconds(100);
    write_mem32(0x2001FFFC, 0x55463200UL);
    // Trigger SYSRESETREQ via SCB->AIRCR (0xE000ED0C = 0x05FA0004)
    write_mem32(0xE000ED0C, 0x05FA0004);
    delay(20);
    // Reconnect after reset and ensure CPU is not halted
    if (connect_and_enable_ahb_ap(0)) {
      write_mem32(0xE000EDF0, 0xA05F0001);
    }
    Serial.println(F("[SWD] STM32 SYSRESETREQ triggered (Bootloader UF2 mode 0x55463200)!"));
  }

  void boot_into_firmware() {
    if (!connect_and_enable_ahb_ap(0)) {
      Serial.println(F("[SWD] FAILED to connect!"));
      return;
    }
    write_mem32(0xE000EDFC, 0x01000000);
    write_mem32(0xE000EDF0, 0xA05F0003);
    delayMicroseconds(100);
    // Set _reboot_cmd = 0xCAFEDEAD at 0x2001FFFC so bootloader jumps to Firmware!
    write_mem32(0x2001FFFC, 0xCAFEDEAD);
    write_mem32(0xE000ED0C, 0x05FA0004);
    delay(20);
    if (connect_and_enable_ahb_ap(0)) {
      write_mem32(0xE000EDF0, 0xA05F0001);
    }
    Serial.println(F("[SWD] STM32 rebooting into Firmware (0xCAFEDEAD)!"));
  }

  void toggle_bootloader() {
    if (!connect_and_enable_ahb_ap(0)) {
      Serial.println(F("[SWD] FAILED to connect!"));
      return;
    }
    write_mem32(0xE000EDFC, 0x01000000);
    write_mem32(0xE000EDF0, 0xA05F0003);
    delayMicroseconds(200);
    uint32_t pc = 0;
    read_core_reg(15, &pc);
    bool in_bootloader = (pc < 0x10000000UL);
    write_mem32(0x2001FFFC, in_bootloader ? 0xCAFEDEADUL : 0x55463200UL);
    write_mem32(0xE000ED0C, 0x05FA0004);
    delay(20);
    if (connect_and_enable_ahb_ap(0)) {
      write_mem32(0xE000EDF0, 0xA05F0001);
    }
    Serial.printf("[BTN] PC=0x%08X -> %s\r\n", (unsigned int)pc,
                  in_bootloader ? "Exiting Bootloader -> EdgeTX" : "Entering UF2 Bootloader");
  }

  bool wait_flash_not_busy(uint32_t timeout_ms = 5000) {
    uint32_t t0 = millis();
    while (millis() - t0 < timeout_ms) {
      uint32_t sr1 = 0;
      if (read_mem32(0x52002010, &sr1)) {
        // BSY1 = bit 0, QW1 = bit 2, WBNE1 = bit 1
        if ((sr1 & 0x00000007UL) == 0) return true;
      }
      delayMicroseconds(100);
    }
    return false;
  }

  bool flash_unlock_and_erase_sector0() {
    if (!connect_and_enable_ahb_ap(0)) return false;
    // Halt CPU
    write_mem32(0xE000EDF0, 0xA05F0003);
    delay(5);

    // Clear all FLASH_CCR1 error flags (0x52002014)
    write_mem32(0x52002014, 0x0FEF0000UL);

    // Check FLASH_CR1 (0x5200200C) LOCK1 (bit 0)
    uint32_t cr1 = 0;
    read_mem32(0x5200200C, &cr1);
    if (cr1 & 1) {
      // Unlock FLASH_KEYR1 (0x52002004)
      write_mem32(0x52002004, 0x45670123UL);
      write_mem32(0x52002004, 0xCDEF89ABUL);
      delay(1);
      read_mem32(0x5200200C, &cr1);
      if (cr1 & 1) {
        Serial.printf("[SWD-FLASH] ERR: Unlock failed! CR1=0x%08X\r\n", (unsigned int)cr1);
        return false;
      }
    }

    if (!wait_flash_not_busy(2000)) return false;

    // Erase Bank 1 Sector 0 (128KB @ 0x08000000): SER1 (bit 2) | PSIZE=64-bit (11b << 4 = 0x30) | SNB1=0 (0 << 8)
    write_mem32(0x5200200C, 0x00000034UL);
    // Set START1 (bit 7 = 0x80)
    write_mem32(0x5200200C, 0x000000B4UL);

    if (!wait_flash_not_busy(10000)) {
      uint32_t sr1 = 0, cr1_now = 0;
      bool r1 = read_mem32(0x52002010, &sr1);
      bool r2 = read_mem32(0x5200200C, &cr1_now);
      Serial.printf("[SWD-FLASH] ERR: Sector 0 erase timeout! r1=%d SR1=0x%08X r2=%d CR1=0x%08X\r\n",
                    r1 ? 1 : 0, (unsigned int)sr1, r2 ? 1 : 0, (unsigned int)cr1_now);
      return false;
    }

    // Clear SER1, enable PG1 (bit 1 = 0x02) | PSIZE=32-bit (10b << 4 = 0x20) -> 0x00000022
    write_mem32(0x52002014, 0x0FEF0000UL);
    write_mem32(0x5200200C, 0x00000022UL);
    return true;
  }

  // Write one 32-byte flash word (8 x uint32_t) to aligned address in 0x08000000..0x0801FFFF
  bool flash_write_32bytes(uint32_t addr, const uint32_t *words8) {
    // Ensure PG1 is set and error flags are clear
    write_mem32(0x52002014, 0x0FEF0000UL);
    write_mem32(0x5200200C, 0x00000022UL);
    for (int i = 0; i < 8; i++) {
      if (!write_mem32(addr + i * 4, words8[i])) return false;
    }
    // Force write buffer flush (FW1 = bit 6 = 0x40) in case a write was skipped
    uint32_t sr1 = 0;
    if (read_mem32(0x52002010, &sr1) && (sr1 & 0x02UL)) {
      write_mem32(0x5200200C, 0x00000062UL);
    }
    return wait_flash_not_busy(500);
  }

  void flash_finish_and_lock() {
    // Clear PG1, set LOCK1 (bit 0)
    write_mem32(0x5200200C, 0x00000001UL);
  }
};

extern SWD_BitBang swd;
