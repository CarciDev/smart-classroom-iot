# Arduino Nano RTC/RGB Controller Setup

## Overview
The Arduino Nano handles the DS1307 RTC and RGB LED, communicating with the TTGO LoRa32 via serial. This solves the GPIO shortage on the TTGO.

---

## Hardware Requirements
- Arduino Nano (or compatible)
- DS1307 RTC Module
- RGB LED (Common Cathode)
- Passive or Active Buzzer
- 3x 220Ω resistors (for RGB LED)
- 1x 100Ω resistor (for Buzzer)
- Jumper wires

---

## Wiring Connections

### DS1307 RTC → Arduino Nano
```
DS1307 RTC          Arduino Nano
VCC (5V)      →     5V
GND           →     GND
SDA           →     A4 (SDA)
SCL           →     A5 (SCL)
```

### RGB LED → Arduino Nano
```
RGB LED (Common Cathode)    Arduino Nano
Red leg   → 220Ω resistor → Pin 9  (PWM)
Green leg → 220Ω resistor → Pin 10 (PWM)
Blue leg  → 220Ω resistor → Pin 11 (PWM)
Common cathode (longest)  → GND
```

### Buzzer → Arduino Nano
```
Buzzer                  Arduino Nano
Positive (+)  → 100Ω → Pin 8
Negative (-)          → GND
```

**Note**: Use 100Ω resistor to limit current and reduce volume if needed.

### Arduino Nano ↔ TTGO LoRa32
```
Arduino Nano        TTGO LoRa32
TX (Pin 1)    →     GPIO 16 (RX2)
RX (Pin 0)    →     GPIO 17 (TX2)
GND           →     GND (shared ground)
```

**IMPORTANT:** 
- **Do NOT power the Nano from TTGO 5V** - use separate USB power for Nano
- Or use a common 5V power supply for both boards
- **MUST share common ground (GND)**

---

## Power Options

### Option 1: Separate USB Power (Recommended for testing)
- TTGO: USB power or battery
- Nano: Separate USB power
- Connect GND between boards

### Option 2: Shared 5V Supply
- Use external 5V power supply (2A minimum)
- Connect 5V to both boards
- Connect GND to both boards

### Option 3: TTGO Powers Nano (Not recommended - high current draw)
- TTGO 5V pin → Nano VIN
- Shared GND
- May cause brownout with both boards + peripherals

---

## Step-by-Step Setup

### Step 1: Program Arduino Nano
1. Open `arduino_nano_rtc_rgb.ino` in Arduino IDE
2. Install libraries:
   - RTClib by Adafruit
3. Select **Tools → Board → Arduino Nano**
4. Select **Tools → Processor → ATmega328P (Old Bootloader)** if new Nano
5. Select correct COM port
6. Upload code to Nano
7. Open Serial Monitor (9600 baud) - should see "OK:Nano ready"

### Step 2: Wire DS1307 RTC to Nano
1. Connect VCC → 5V
2. Connect GND → GND
3. Connect SDA → A4
4. Connect SCL → A5
5. Ensure CR2032 battery is installed in RTC module

### Step 3: Wire RGB LED to Nano
1. Insert RGB LED into breadboard (identify cathode - longest leg)
2. Connect Red leg → 220Ω → Nano Pin 9
3. Connect Green leg → 220Ω → Nano Pin 10
4. Connect Blue leg → 220Ω → Nano Pin 11
5. Connect cathode (longest leg) → GND

Test: Send `RGB:255,0,0` in Serial Monitor → LED should turn red

### Step 4: Wire Buzzer to Nano
1. Identify buzzer polarity (+ positive, - negative/GND)
2. Connect Buzzer positive (+) → 100Ω → Nano Pin 8
3. Connect Buzzer negative (-) → GND

Test: Send `BUZZ:1000,500` in Serial Monitor → Buzzer should beep

### Step 5: Wire Nano to TTGO
1. **Disconnect Nano from USB**
2. Connect Nano TX (Pin 1) → TTGO GPIO 16
3. Connect Nano RX (Pin 0) → TTGO GPIO 17
4. Connect Nano GND → TTGO GND
5. Power Nano via separate USB or 5V supply

### Step 5: Test Communication
1. Upload `test_nano_communication.cpp` to TTGO
2. Open Serial Monitor (115200 baud)
3. Should see:
   - "✓ Arduino Nano connected!"
   - Time from RTC
   - RGB cycling through colors

---

## Troubleshooting

### "Arduino Nano not responding"
- Check wiring: TX→RX, RX→TX (crossed)
- Ensure shared GND connection
- Verify Nano is powered on (onboard LED should be on)
- Check baud rate matches (9600)
- Try disconnecting and reconnecting Nano power

### "ERROR:RTC not found"
- Check I2C wiring (SDA→A4, SCL→A5)
- Verify RTC module has 5V power
- Check CR2032 battery in RTC
- Try different RTC module

### RGB LED doesn't light
- Check common cathode is grounded
- Verify 220Ω resistors are in place
- Test LED orientation (rotate 180° if wrong)
- Check pin numbers (9, 10, 11)

### Only some RGB colors work
- Check individual resistors
- Test each color separately: `RGB:255,0,0`, `RGB:0,255,0`, `RGB:0,0,255`
- May have burned-out LED channel

### Garbled serial output
- Ensure both boards share common ground
- Check baud rate (Nano: 9600, TTGO: 115200 for debug)
- Try shorter wires for serial connection

---

## Serial Protocol Reference

### Commands (TTGO → Nano)
```
RGB:R,G,B          Set RGB color (0-255 each)
                   Example: RGB:255,128,0 (orange)

TIME:GET           Request current time
                   Response: TIME:2025-11-18 19:30:00

TIME:SET,UNIX      Set time using Unix timestamp
                   Example: TIME:SET,1700342400

BUZZ:FREQ,DUR      Play buzzer tone
                   Example: BUZZ:1000,500 (1kHz for 500ms)

BUZZ:OFF           Stop buzzer immediately

PING               Check if Nano is alive
                   Response: PONG
```

### Responses (Nano → TTGO)
```
OK:message         Command succeeded
ERROR:message      Command failed
TIME:YYYY-MM-DD HH:MM:SS  Time response
PONG              Ping response
```

---

## Integration with Door Node

Once tested, integrate into DoorNode class:

```cpp
// In DoorNode.h
#include "NanoController.h"
HardwareSerial NanoSerial(2);
NanoController nano;

// In DoorNode::begin()
nano.begin(9600);

// To set RGB
nano.setRGB(255, 0, 0);  // Red

// To get time
char timeStr[32];
nano.getTime(timeStr, sizeof(timeStr));
```

---

## Benefits of This Setup

✅ Frees GPIO 21/22 on TTGO (can be used for other I2C devices)
✅ Frees GPIO 19/25/27 on TTGO (can enable LoRa!)
✅ Nano has plenty of pins for expansion
✅ RTC and RGB isolated from TTGO noise
✅ Can add more features to Nano (buzzer, extra LEDs, sensors)
✅ No I2C conflicts

---

## Next Steps

1. Test basic communication with test program
2. Verify RTC time accuracy
3. Test all RGB colors
4. Integrate into DoorNode class
5. Test with e-ink display and fingerprint sensor
6. Enable LoRa (now possible!)

---

**Created**: November 18, 2025
**Status**: Ready for testing
