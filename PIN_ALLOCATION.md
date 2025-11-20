# TTGO LoRa32 v1 Pin Allocation Analysis for Door Node

## Available Pins
```
36, 39, RST, 34, 35, 14, 12, 13, 15, 02, 00, 04, 25, 21, TXD, RXD, 22, 23, 19, LoRa1, LoRa2, 26, GND, 3.3V, GND, 5V
```

---

## Current Pin Assignments (from DoorNode.h)

### E-Ink Display (Software SPI)
- **GPIO 13** - EPD_MOSI (Data Out)
- **GPIO 4** - EPD_SCK (Clock)
- **GPIO 14** - EPD_DC (Data/Command)
- **GPIO 15** - EPD_CS (Chip Select)
- **GPIO 12** - EPD_RESET (Reset)
- **GPIO 35** - EPD_BUSY (Input-only, status signal)

### Arduino Nano Controller (UART1)
- **GPIO 21** - NANO_RX (RX from Nano)
- **GPIO 22** - NANO_TX (TX to Nano)
- **Nano Controls**: RTC (DS1307), RGB LED, Buzzer

### Status LED (On TTGO)
- **GPIO 2** - STATUS_LED_PIN (Onboard LED)

### R503 Fingerprint Sensor (UART2)
- **GPIO 39** - FINGERPRINT_RX (Input-only, from sensor TX)
- **GPIO 0** - FINGERPRINT_TX (to sensor RX) ⚠️ BOOT pin - don't hold LOW at boot
- **GPIO 34** - FINGERPRINT_WAKEUP (Optional, input-only)

### LoRa Radio (Commented out but reserved)
- GPIO 18 - LORA_CS (commented)
- **GPIO 14** - LORA_RST ⚠️ **CONFLICT WITH EPD_DC**
- **GPIO 26** - LORA_DIO0 ⚠️ **CONFLICT WITH RGB_RED_PIN**
- GPIO 33 - LORA_DIO1 (not exposed on headers)

---

## Pin Status Analysis

### ✅ AVAILABLE PINS (Not currently used)
- **GPIO 36** - Input-only, ADC1_CH0
- **GPIO 39** - Input-only, ADC1_CH3
- **GPIO 34** - Input-only, ADC1_CH6

### ⚠️ INPUT-ONLY PINS (Cannot be used for LED outputs)
- GPIO 36, 39, 34, 35 - Can only read signals, cannot drive LEDs

### 🔴 OCCUPIED PINS
| GPIO | Function | Notes |
|------|----------|-------|
| 0 | Fingerprint TX | BOOT pin - safe after boot |
| 2 | Status LED | Onboard LED |
| 4 | E-Ink SCK | Display clock |
| 12 | E-Ink RESET | Display reset |
| 13 | E-Ink MOSI | Display data |
| 14 | E-Ink DC | Data/Command select |
| 15 | E-Ink CS | Chip select |
| 21 | Nano RX | UART from Nano |
| 22 | Nano TX | UART to Nano |
| 34 | Fingerprint WAKEUP | Input-only, optional |
| 35 | E-Ink BUSY | Input-only |
| 39 | Fingerprint RX | Input-only, from sensor |

### ✅ NO PIN CONFLICTS

**LoRa Status**: Disabled by default (`#ifdef ENABLE_LORA`). When needed, conditional compilation allows LoRa integration.

**Architecture Notes**:
1. **RGB LED, RTC, Buzzer offloaded to Arduino Nano** - Saves 5 GPIO pins on TTGO
2. **GPIO 39 (input-only)** perfect for FINGERPRINT_RX
3. **GPIO 0 BOOT pin** safe for UART TX after boot completes
4. **GPIO 21/22** used for UART to Nano instead of I2C

---

## 💡 IMPLEMENTED SOLUTION: Arduino Nano Offload

**Problem**: TTGO LoRa32 has insufficient GPIO pins for all peripherals

**Solution**: Offload RTC, RGB LED, and Buzzer to Arduino Nano

### Architecture Benefits:
1. **Frees 5 GPIO pins** (19, 21, 22, 25, 26) on TTGO
2. **GPIO 21/22 now used for UART** to Nano (simple 2-wire connection)
3. **GPIO 39 (input-only)** perfect for fingerprint sensor RX
4. **No pin conflicts** with LoRa when enabled
5. **Scalable** - can add more features to Nano without using TTGO pins

### Nano Connections:
- **D0 (RX)** ← TTGO GPIO 22 (TX)
- **D1 (TX)** → TTGO GPIO 21 (RX)
- **D9, D10, D11** → RGB LED (PWM)
- **A4, A5** → DS1307 RTC (I2C)
- **D3** → Buzzer (PWM)

### UART Protocol (9600 baud):
- `RGB:r,g,b\n` - Set RGB LED color
- `TIME:GET\n` - Get RTC time
- `TIME:SET,timestamp\n` - Set RTC time
- `BUZZ:freq,dur\n` - Play buzzer tone
- `PING\n` - Test connection

See **NANO_SETUP.md** and **TTGO_NANO_WIRING.md** for details.

---

## ✅ FINAL PIN ASSIGNMENTS (IMPLEMENTED)

### E-Ink Display (Software SPI)
- **GPIO 13** - EPD_MOSI (Data Out)
- **GPIO 4** - EPD_SCK (Clock)
- **GPIO 14** - EPD_DC (Data/Command)
- **GPIO 15** - EPD_CS (Chip Select)
- **GPIO 12** - EPD_RESET (Reset)
- **GPIO 35** - EPD_BUSY (Input-only) ✅

### Arduino Nano Controller (UART1)
- **GPIO 21** - NANO_RX (from Nano D1)
- **GPIO 22** - NANO_TX (to Nano D0)
- **Controls**: RTC, RGB LED, Buzzer (see NANO_SETUP.md)

### Status LED
- **GPIO 2** - STATUS_LED_PIN (Onboard LED)

### R503 Fingerprint Sensor (UART2)
- **GPIO 39** - FINGERPRINT_RX (Input-only, from sensor TX)
- **GPIO 0** - FINGERPRINT_TX (to sensor RX, BOOT pin - safe after boot)
- **GPIO 34** - FINGERPRINT_WAKEUP (Optional, input-only)

### Door Sensor (Optional)
- **GPIO 34** - DOOR_SENSOR_PIN (Input-only, requires external 10kΩ pullup)

### LoRa Radio (Conditional - `#ifdef ENABLE_LORA`)
- **GPIO 18** - LORA_CS (Chip Select, hardware SPI)
- **GPIO 23** - LORA_RST (Reset, shares with e-ink when LoRa disabled)
- **GPIO 26** - LORA_DIO0 (Interrupt 0)
- **GPIO 33** - LORA_DIO1 (Interrupt 1, not exposed on headers)

**Note**: LoRa is disabled by default to avoid conflicts. Enable with build flag `-D ENABLE_LORA`

---

## 📊 PIN USAGE SUMMARY

### Used: 10 GPIOs (+ 2 optional)
- E-Ink Display: 6 pins (4, 12, 13, 14, 15, 35)
- Nano UART: 2 pins (21, 22)
- Fingerprint: 2 pins (0, 39) + optional WAKEUP (34)
- Status LED: 1 pin (2)

### Free for Expansion:
- GPIO 25, 26, 27 (if LoRa not used)
- GPIO 36 (input-only)

### Input-Only Pins Utilized:
- GPIO 35 (E-Ink BUSY)
- GPIO 39 (Fingerprint RX)
- GPIO 34 (Fingerprint WAKEUP / Door Sensor)

---

**Last Updated**: November 19, 2025  
**Status**: ✅ Fully implemented with Nano offload architecture

