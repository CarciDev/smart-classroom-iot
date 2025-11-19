# TTGO LoRa32 to Arduino Nano Wiring Guide

## Overview
Connect the TTGO LoRa32 to Arduino Nano for RTC/RGB LED offload via serial communication.

---

## Serial Connection Options

### Option 1: Using Old RTC Pins (GPIO 21/22) - RECOMMENDED
Since we moved RTC and RGB to the Nano, **GPIO 21 and GPIO 22 are now free** on the TTGO!

```
Arduino Nano        TTGO LoRa32
TX (Pin 1)    →     GPIO 21 (can be RX)
RX (Pin 0)    →     GPIO 22 (can be TX)
GND           →     GND
```

**Advantages:**
- Uses the freed-up RTC pins (21/22)
- Clean pin allocation
- No conflicts with other peripherals

**Code Configuration:**
```cpp
// In your TTGO code
HardwareSerial NanoSerial(1);  // UART1
NanoSerial.begin(9600, SERIAL_8N1, 21, 22);  // RX=21, TX=22
```

---

### Option 2: Using UART2 (GPIO 16/17) - Alternative
If you need GPIO 21/22 for other I2C devices:

```
Arduino Nano        TTGO LoRa32
TX (Pin 1)    →     GPIO 16 (RX2)
RX (Pin 0)    →     GPIO 17 (TX2)
GND           →     GND
```

**Code Configuration:**
```cpp
// In your TTGO code
HardwareSerial NanoSerial(2);  // UART2
NanoSerial.begin(9600, SERIAL_8N1, 16, 17);  // RX=16, TX=17
```

---

## Complete TTGO to Nano Wiring

### Recommended Setup (Using GPIO 21/22)

```
┌─────────────────────┐         ┌─────────────────────┐
│   TTGO LoRa32 v1    │         │   Arduino Nano      │
├─────────────────────┤         ├─────────────────────┤
│                     │         │                     │
│  GPIO 22 (TX) ──────┼────────→│  RX (Pin 0)         │
│  GPIO 21 (RX) ←─────┼─────────│  TX (Pin 1)         │
│  GND          ──────┼─────────│  GND                │
│                     │         │                     │
└─────────────────────┘         └─────────────────────┘
```

**Important Notes:**
- **Cross connection**: TTGO TX → Nano RX, TTGO RX → Nano TX
- **Shared ground is MANDATORY**
- **Power Nano separately** (via USB or dedicated 5V supply)

---

## Pin Summary

### TTGO LoRa32 - Pin Usage After Nano Offload

| GPIO | Original Use | New Use | Notes |
|------|-------------|---------|-------|
| 21 | RTC SDA | Serial RX (Nano) | Freed from RTC |
| 22 | RTC SCL | Serial TX (Nano) | Freed from RTC |
| 27 | RGB Red | ❌ Not used | LoRa MOSI conflict |
| 25 | RGB Green | ❌ Not used | Moved to Nano |
| 19 | RGB Blue | ❌ Not used | Moved to Nano |
| 0 | R503 TX | R503 TX | Fingerprint sensor |
| 23 | R503 RX | R503 RX | Fingerprint sensor |
| 13-15 | E-ink | E-ink | Display |
| 35 | E-ink Busy | E-ink Busy | Display (input-only) |

### Arduino Nano - Pin Assignments

| Pin | Function | Connection |
|-----|----------|------------|
| A4 | I2C SDA | DS1307 RTC SDA |
| A5 | I2C SCL | DS1307 RTC SCL |
| 9 | PWM | RGB Red (through 220Ω) |
| 10 | PWM | RGB Green (through 220Ω) |
| 11 | PWM | RGB Blue (through 220Ω) |
| 8 | Digital | Buzzer (through 100Ω) |
| 0 (RX) | Serial RX | TTGO GPIO 22 (TX) |
| 1 (TX) | Serial TX | TTGO GPIO 21 (RX) |
| GND | Ground | Shared ground with TTGO |

---

## Power Configuration

### ⚠️ CRITICAL: Do NOT power Nano from TTGO 5V pin
The combined current draw of both boards + peripherals can exceed safe limits.

### Recommended: Dual USB Power (for development/testing)
```
TTGO:  USB cable to computer (programming + power)
Nano:  Separate USB cable to computer/power adapter
       Connect GND wire between TTGO and Nano
```

### Alternative: Shared External 5V Supply
```
5V Power Supply (2A minimum)
  ├─→ TTGO 5V pin
  ├─→ Nano VIN pin
  └─→ Common GND
```

---

## Step-by-Step Connection

1. **Power OFF both boards**

2. **Connect Serial Communication:**
   - Nano TX (Pin 1) → TTGO GPIO 21
   - Nano RX (Pin 0) → TTGO GPIO 22
   
3. **Connect Ground:**
   - Nano GND → TTGO GND (use short wire)

4. **Power Nano:**
   - Connect Nano USB cable to computer or 5V adapter

5. **Power TTGO:**
   - Connect TTGO USB cable

6. **Verify Connection:**
   - Upload test program to TTGO
   - Open Serial Monitor (115200 baud)
   - Should see "✓ Arduino Nano connected!"

---

## Testing the Connection

### Upload to Nano:
```bash
cd /Users/davidcarciente/Documents/PlatformIO/Projects/SOEN422_FinalProject
pio run -e nano -t upload
```

### Upload Test to TTGO:
Copy `test_nano_communication.cpp` to `src/main.cpp`, then:
```bash
pio run -e ttgo-lora32-v1 -t upload
pio device monitor -b 115200
```

### Expected Output:
```
Testing Nano Communication...
✓ Arduino Nano connected!
Current time: 2025-11-18 19:45:30
Testing RGB colors...
✓ Red
✓ Green
✓ Blue
Testing buzzer...
♪ Playing melody...
All tests passed!
```

---

## Code Example

### TTGO Code:
```cpp
#include <Arduino.h>
#include "NanoController.h"

// Use old RTC pins for serial
HardwareSerial NanoSerial(1);
NanoController nano(&NanoSerial);

void setup() {
    Serial.begin(115200);
    
    // Initialize with GPIO 21 (RX) and 22 (TX)
    NanoSerial.begin(9600, SERIAL_8N1, 21, 22);
    
    if (nano.ping()) {
        Serial.println("✓ Nano connected!");
    } else {
        Serial.println("✗ Nano not responding");
    }
}

void loop() {
    // Set RGB to red
    nano.setRGB(255, 0, 0);
    delay(1000);
    
    // Get time
    char timeStr[32];
    if (nano.getTime(timeStr, sizeof(timeStr))) {
        Serial.println(timeStr);
    }
    
    delay(1000);
}
```

---

## Troubleshooting

### "Nano not responding"
- Check TX/RX cross connection (TX→RX, RX→TX)
- Verify shared GND connection
- Ensure Nano is powered and has firmware uploaded
- Check baud rate (9600 for Nano communication)

### Garbled serial data
- Verify GND is connected between boards
- Check for loose wiring
- Try shorter wires for serial connection
- Ensure no other device is using GPIO 21/22

### "No matches found" in grep
- GPIO 21/22 are now freed up from RTC
- These pins are available for serial communication
- No conflicts with other peripherals

---

## Benefits of Using GPIO 21/22

✅ **Freed from RTC** - No longer needed since RTC moved to Nano  
✅ **No conflicts** - Not used by LoRa, e-ink, or fingerprint sensor  
✅ **Clean design** - Logical reuse of old RTC pins  
✅ **Future I2C** - Can still use these pins for other I2C devices if needed (ESP32 supports I2C on any GPIO)  

---

**Created:** November 18, 2025  
**Last Updated:** November 18, 2025  
**Status:** Ready for implementation
