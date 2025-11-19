# TTGO LoRa32 Weather Station

Complete environmental monitoring system for room comfort assessment with tri-color eInk display, multiple sensors, LoRa communication, and automatic fan control.

## 🎯 Project Overview

This weather station monitors:
- **Temperature & Humidity** (DHT22 sensor)
- **Noise Level** (analog sound sensor)
- **Room Activity** (PIR motion sensor)
- **User Feedback** (Good/Bad rating buttons)

It calculates a **Comfort Score** (0-100) and automatically controls a fan via relay based on environmental conditions.

## 📁 Project Structure

```
SOEN422_FinalProject/
├── include/
│   └── WeatherStation.h          # Complete class interface with pinout docs
├── src/
│   ├── main.cpp                   # Test program with 5-second fan test
│   ├── WeatherStation.cpp         # Full weather station implementation
│   └── main.cpp.old_eink_test    # Backup of previous eInk test
├── platformio.ini                 # PlatformIO configuration with libraries
├── WIRING_GUIDE.md               # **START HERE** - Complete wiring instructions
├── EINK_SETUP.md                 # E-ink display setup reference
├── IMAGE_GUIDE.md                # How to load images on display
└── README.md                     # This file
```

## 🚀 Quick Start

### 1. Read the Wiring Guide
**⚠️ Start with `WIRING_GUIDE.md` for complete connection instructions!**

### 2. Install PlatformIO
If you haven't already:
```bash
# VS Code: Install PlatformIO IDE extension
# Or command line:
pip install platformio
```

### 3. Build and Upload
```bash
cd SOEN422_FinalProject
pio run --target upload
pio device monitor
```

### 4. Watch the Test Sequence
1. **Initialization**: All hardware components initialize
2. **5-Second Fan Test**: Relay activates fan for 5 seconds
3. **Continuous Monitoring**: Sensors read every 5 seconds
4. **Display Updates**: Every 30 seconds (testing mode)
5. **LoRa Transmission**: Every 60 seconds
6. **Button Testing**: Press to rate room (GOOD/BAD)

## 📊 Features

### Environmental Monitoring
- **Temperature**: DHT22 sensor (±0.5°C accuracy)
- **Humidity**: DHT22 sensor (±2% accuracy)
- **Noise Level**: Analog sound sensor (mapped to approximate dB)
- **Motion Activity**: PIR sensor tracks events over 15-minute window

### Comfort Score Algorithm
Weighted calculation:
- **40% Temperature** (optimal 20-23°C)
- **30% Humidity** (optimal 40-60%)
- **20% Noise** (optimal <60dB)
- **10% Activity** (optimal 2-5 events/15min)

### Automatic Fan Control
Fan activates when:
- Temperature > 24°C
- Comfort score < 60 (temperature-related)

Fan deactivates when:
- Temperature < 22°C
- Room empty for >30 minutes (energy saving)
- Optimal conditions reached

### Display (2.7" Tri-Color E-Ink)

Cleaner UI matching mockup design:
- **Black header bar** with white text: "E-Ink Display - Weather Station"
- **Large temperature** display (size 3 font)
- **Large humidity** display (size 3 font)
- **Comfort score** with status text (Good/Fair/Poor - red if Poor)
- **Call to action**: "Kindly Leave a Rating!"
- **Bottom button labels** in bordered boxes:
  - Left box: "GOOD!" (GPIO 34 button)
  - Right box: "BAD!" (GPIO 39 button)
- Updates every **30 seconds** (testing mode)

### User Feedback
- **Good Button** (GPIO 34): Positive rating + buzzer chirp
- **Bad Button** (GPIO 39): Negative rating + buzzer chirp
- Ratings stored in circular buffer (last 10)

### LoRa Communication
Transmits status packets every 60 seconds:
- Node ID
- Temperature, humidity, noise, motion
- Comfort score
- Fan status
- Timestamp
- Checksum

## 🔌 Hardware Pinout Summary

| Component | GPIO | Type | Notes |
|-----------|------|------|-------|
| **E-Ink Display** | 13, 4, 14, 15, 12, 35 | Software SPI | 264x176 tri-color |
| **DHT22** | 22 | Digital | Needs 4.7kΩ pullup |
| **PIR** | 25 | Digital Input | Interrupt-driven |
| **Sound** | 36 | Analog (ADC1) | Input-only pin |
| **Button GOOD** | 34 | Digital Input | Needs 10kΩ pullup |
| **Button BAD** | 39 | Digital Input | Needs 10kΩ pullup |
| **Buzzer** | 2 | PWM Output | 100Ω resistor |
| **Relay (Fan)** | 0 | Digital Output | BOOT pin! |
| **LoRa** | 5, 19, 27, 18, 23, 26 | Hardware SPI | Built-in |

**See `WIRING_GUIDE.md` for detailed connections!**

## ⚠️ Critical Wiring Notes

1. **External Pullup Resistors Required**:
   - GPIO 34, 39 (buttons): 10kΩ to 3.3V
   - GPIO 22 (DHT22 data): 4.7kΩ to 3.3V

2. **GPIO 0 (Relay)**:
   - Shares BOOT button - don't hold during power-on
   - Fan test runs immediately after initialization

3. **ADC Channels**:
   - Sound sensor on GPIO 36 (ADC1_CH0)
   - WiFi is NOT used, so ADC2 pins available if needed

4. **Power Supply**:
   - Use 5V 2A USB adapter for stable operation
   - Fan requires external power (don't power from TTGO!)

## 📦 Dependencies (Auto-installed by PlatformIO)

```ini
lib_deps = 
    # E-Ink Display
    adafruit/Adafruit GFX Library@^1.12.4
    adafruit/Adafruit EPD@^4.5.4
    adafruit/Adafruit BusIO@^1.16.1
    
    # DHT22 Sensor
    adafruit/DHT sensor library@^1.4.6
    adafruit/Adafruit Unified Sensor@^1.1.14
    
    # LoRa Radio
    jgromes/RadioLib@^6.6.0
```

## 🎛️ Configuration Options

Edit `include/WeatherStation.h` to customize:

### Display Update Interval

```cpp
#define DISPLAY_UPDATE_INTERVAL 30000  // 30 seconds (testing mode)
```

For production, change to 180000 (3 minutes).

### LoRa Frequency
```cpp
#define LORA_FREQUENCY 915.0  // 915 MHz (US), 868 MHz (EU), 433 MHz (Asia)
```

### Relay Type
```cpp
#define RELAY_ACTIVE_HIGH true  // false for active-low relays
```

### Fan Control Thresholds
```cpp
#define FAN_ON_TEMP 24.0   // Turn on when temp exceeds this
#define FAN_OFF_TEMP 22.0  // Turn off when temp drops below this
```

### Comfort Score Thresholds
```cpp
#define TEMP_OPTIMAL_MIN 20.0
#define TEMP_OPTIMAL_MAX 23.0
#define HUMIDITY_OPTIMAL_MIN 40.0
#define HUMIDITY_OPTIMAL_MAX 60.0
#define NOISE_THRESHOLD_GOOD 50
```

## 📈 Serial Monitor Output

Connect at 115200 baud to see:
- Initialization sequence
- Pin configuration table
- 5-second fan test countdown
- Sensor readings every 5 seconds
- Comfort score calculations
- LoRa transmission status
- Button press events
- Status report every 30 seconds

Example:
```
╔═══════════════════════════════════════════╗
║   TTGO LoRa32 Weather Station Prototype  ║
║          Board: v1.6.1                    ║
╚═══════════════════════════════════════════╝

PINOUT CONFIGURATION:
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
E-Ink Display (Software SPI):
  MOSI → GPIO 13 | SCK → GPIO 4
  DC → GPIO 14   | CS → GPIO 15
  RST → GPIO 12  | BUSY → GPIO 35
...

=== Weather Station Initialization ===
Configuring GPIO pins...
  Relay Pin (GPIO 0): OUTPUT
  Buzzer Pin (GPIO 2): OUTPUT
  PIR Pin (GPIO 25): INPUT
  ...

Initializing DHT22 sensor...
  DHT22 ready

Initializing E-Ink display...
  E-Ink display ready (264x176 tri-color)
  Updating display (this takes ~15 seconds)...
  Display updated

Initializing LoRa SX1276 radio...
  Frequency: 915.0 MHz
  LoRa radio initialized successfully

╔═══════════════════════════════════════════╗
║        FAN TEST MODE - 5 SECONDS          ║
╚═══════════════════════════════════════════╝
  Fan ON... 5 seconds remaining
  Fan ON... 4 seconds remaining
  Fan ON... 3 seconds remaining
  Fan ON... 2 seconds remaining
  Fan ON... 1 seconds remaining
  Fan OFF - Test complete!

Sensors - Temp: 23.5°C, Humidity: 55%, Noise: 1024, Motion: 0/15min
Comfort Score: 85 (Temp: 100, Hum: 100, Noise: 75, Activity: 60)
```

## 🧪 Testing Checklist

- [ ] Power LED lights up
- [ ] Serial monitor shows initialization
- [ ] Fan runs for 5 seconds at startup
- [ ] DHT22 shows valid temperature/humidity
- [ ] PIR detects motion (wave hand in front)
- [ ] Sound sensor reacts to noise (clap)
- [ ] Button presses trigger buzzer + serial message
- [ ] Display shows comfort score (wait 3 minutes)
- [ ] LoRa transmits every 60 seconds (check serial)

## 🐛 Troubleshooting

### DHT22 Read Failed
- Check 4.7kΩ pullup resistor
- Verify wiring (VCC, DATA, GND)
- Try different DHT22 sensor

### Buttons Don't Work
- Verify 10kΩ pullup resistors to 3.3V
- Check GPIO 34/39 connections
- Test with multimeter (should read 3.3V when not pressed)

### Display Not Updating
- Check all 9 wire connections
- Verify pin assignments match code
- Wait full 15 seconds for refresh

### LoRa Failed
- Ensure antenna is connected
- Check frequency setting for your region
- Can proceed without LoRa for testing

### Brownout/Resets
- Use 2A USB power supply (not computer USB)
- Check for short circuits
- Verify all ground connections

See `WIRING_GUIDE.md` for detailed troubleshooting!

## 📝 Code Architecture

### WeatherStation Class
- **Initialization**: `begin()` - Sets up all hardware
- **Main Loop**: `update()` - Non-blocking timing-based updates
- **Sensors**: `readSensors()` - Reads all sensors
- **Comfort**: `calculateComfortScore()` - Weighted algorithm
- **Display**: `updateDisplay()` - E-ink refresh (blocking ~15s)
- **Fan**: `updateFanControl()` - Automatic control logic
- **LoRa**: `sendLoRaPacket()` - Transmit status
- **Buttons**: `checkButtons()` - Process button presses

### Interrupt Handlers
- PIR motion sensor (RISING edge)
- Button 1 (FALLING edge with debounce)
- Button 2 (FALLING edge with debounce)

## 🔮 Future Enhancements (Door Node)

This Weather Station will communicate with a **Door Node** that:
- Receives LoRa status packets
- Displays room status on door-mounted eInk
- Shows custom messages based on comfort level
- Indicates room occupancy

Door Node implementation coming soon!

## 📄 License

Educational project for SOEN422 Final Project

## 👤 Author

David Carciente  
November 17, 2025

---

**🎉 Happy Building! Check out `WIRING_GUIDE.md` to get started!**
