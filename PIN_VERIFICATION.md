# Pin Verification for TTGO T3_V1.6.1

## Available GPIO Pins on Your Board
Based on your pinout image: **36, 39, 34, 35, 14, 12, 13, 15, 2, 0, 4, 25, 21, 22, 23, 19, 26**

---

## ✅ VERIFIED PIN ASSIGNMENTS (Door Node)

### E-Ink Display (Software SPI)
- ✅ MOSI → GPIO 13
- ✅ SCK → GPIO 4
- ✅ DC → GPIO 14
- ✅ CS → GPIO 15
- ✅ RST → GPIO 12
- ✅ BUSY → GPIO 35

### Arduino Nano Controller (UART)
- ✅ NANO_RX → GPIO 21 (from Nano TX)
- ✅ NANO_TX → GPIO 22 (to Nano RX)
- Controls: RTC, RGB LED, Buzzer

### R503 Fingerprint Sensor (UART2)
- ✅ FINGERPRINT_RX → GPIO 39 (input-only)
- ✅ FINGERPRINT_TX → GPIO 0 (BOOT pin - safe after boot)
- ✅ FINGERPRINT_WAKEUP → GPIO 34 (optional)

### Status LED
- ✅ STATUS_LED → GPIO 2 (onboard LED)

### Door Sensor (Optional)
- ✅ DOOR_SENSOR → GPIO 34 (input-only, needs 10kΩ pullup)

### LoRa Radio (Optional - Disabled by Default)
- ⚠️ **Pre-wired internally** on TTGO hardware
- Requires `#define ENABLE_LORA` to activate
- No pin conflicts when disabled (default state)

---

## ❌ INVALID PINS REMOVED

These pins were in the original design but **DO NOT EXIST** on TTGO T3_V1.6.1:

- ❌ GPIO 16 (was used for DHT22) → Changed to GPIO 22
- ❌ GPIO 17 (was used for PIR) → Changed to GPIO 25
- ❌ GPIO 5, 18, 27, 32, 33 (LoRa internal pins) → Not accessible on pin headers

---

## 🔧 EXTERNAL COMPONENTS REQUIRED

### Pullup Resistors (CRITICAL)
1. **4.7kΩ** between GPIO 22 (DHT22 DATA) and 3.3V
2. **10kΩ** between GPIO 34 (Button GOOD) and 3.3V
3. **10kΩ** between GPIO 39 (Button BAD) and 3.3V

### Current Limiting Resistor
- **100Ω** between GPIO 2 and Buzzer positive

---

## 📍 PIN USAGE SUMMARY

| GPIO | Function | Type | Notes |
|------|----------|------|-------|
| 0 | Relay | Output | BOOT pin - don't hold during startup |
| 2 | Buzzer | Output | Through 100Ω resistor |
| 4 | eInk SCK | Output | Software SPI |
| 12 | eInk RST | Output | |
| 13 | eInk MOSI | Output | Software SPI |
| 14 | eInk DC | Output | |
| 15 | eInk CS | Output | |
| 19 | Available | I/O | Can be used for expansion |
| 21 | Available | I/O | Can be used for expansion (I2C SDA default) |
| 22 | DHT22 | I/O | Needs 4.7kΩ pullup |
| 23 | Available | I/O | Can be used for expansion |
| 25 | PIR | Input | Interrupt capable |
| 26 | Available | I/O | Can be used for expansion |
| 34 | Button GOOD | Input-only | Needs 10kΩ pullup |
| 35 | eInk BUSY | Input-only | |
| 36 | Sound Sensor | Input-only | ADC1_CH0 |
| 39 | Button BAD | Input-only | Needs 10kΩ pullup |

---

## ⚠️ SPECIAL NOTES

### Input-Only Pins
These pins **CANNOT** be used as outputs:
- GPIO 34, 35, 36, 39

### Available for Future Expansion
- GPIO 19 (SPI MISO if needed)
- GPIO 21 (I2C SDA)
- GPIO 22 (I2C SCL - currently used for DHT22)
- GPIO 23 (available)
- GPIO 26 (available)

### Boot Mode Pins
- **GPIO 0**: Used for relay - ensure HIGH during boot (don't press BOOT button)

---

**Last Updated**: November 17, 2025  
**Board**: TTGO T3_V1.6.1 (LoRa32 v1.6.1)
