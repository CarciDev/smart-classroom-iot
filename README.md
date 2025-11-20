# TTGO LoRa32 Smart Room Monitoring System

Complete dual-system environmental monitoring with **Weather Station** and **Door Node** featuring tri-color eInk displays, biometric authentication, and optional LoRa wireless communication.

## 🎯 Project Overview

### Weather Station
Monitors environmental conditions:
- **Temperature & Humidity** (DHT22 sensor)
- **Noise Level** (analog sound sensor)
- **Room Activity** (PIR motion sensor)
- **User Feedback** (Good/Bad rating buttons)
- **Comfort Score** (0-100) calculation
- **Automatic fan control** via relay

### Door Node (✅ Fully Implemented)
Authentication and status display system:
- **R503 Fingerprint Sensor** for biometric authentication
- **Web-based admin panel** with QR code access
- **2.7" Tri-color E-Ink Display** showing room status or access PIN
- **Arduino Nano Controller** offloads RTC, RGB LED, and buzzer
- **Class schedule display** from RTC
- **Room status visualization** with occupancy and comfort data
- **Optional LoRa** receiver (disabled by default)

## 📁 Project Structure

```
SOEN422_FinalProject/
├── include/
│   ├── WeatherStation.h          # Weather Station interface
│   ├── DoorNode.h                # Door Node main orchestrator
│   ├── NanoController.h          # Arduino Nano UART interface
│   └── CommonTypes.h             # Shared data structures
├── src/
│   ├── main_weather_station.cpp  # Weather Station entry point
│   ├── main_door_node.cpp        # Door Node entry point  
│   ├── WeatherStation.cpp        # Weather Station implementation
│   ├── DoorNode.cpp              # Door Node implementation (legacy)
│   └── DoorNode/                 # Modular Door Node components
│       ├── Auth/                 # Fingerprint authentication
│       ├── Display/              # E-Ink rendering modules
│       ├── Hardware/             # GPIO and hardware management
│       ├── Web/                  # Web server and admin panel
│       ├── Schedule/             # RTC and class schedule
│       ├── Core/                 # LoRa communication (optional)
│       └── Utils/                # Comfort calculation, validation
├── arduino_nano_rtc_rgb/     # Arduino Nano firmware (RTC/RGB/Buzzer)
├── test/                     # Individual component tests
├── platformio.ini            # Build configuration
├── WIRING_GUIDE.md           # Weather Station wiring
├── DOOR_NODE_WIRING_GUIDE.md # **START HERE for Door Node**
├── DOOR_NODE_REQUIREMENTS.md # Door Node feature documentation
├── NANO_SETUP.md             # Arduino Nano setup guide
├── TTGO_NANO_WIRING.md       # TTGO ⟷ Nano connections
├── PIN_ALLOCATION.md         # Complete GPIO pin analysis
└── README.md                 # This file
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

### 3. Choose Your Build

**Weather Station:**
```bash
cd SOEN422_FinalProject
pio run -e weather_station --target upload
pio device monitor
```

**Door Node:**
```bash
cd SOEN422_FinalProject  
pio run -e door_node --target upload
pio device monitor
```

**Enable LoRa** (optional, disabled by default):
```bash
# Edit platformio.ini and uncomment:
build_flags = -D ENABLE_LORA
# Then rebuild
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

### LoRa Communication (Optional)

**Status**: Disabled by default (`#ifdef ENABLE_LORA`)  
**Purpose**: Wireless data transmission between Weather Station and Door Node

When enabled, Weather Station transmits status packets every 60 seconds:
- Node ID
- Temperature, humidity, noise, motion
- Comfort score
- Fan status  
- Timestamp
- Checksum

**To enable**: Add `-D ENABLE_LORA` to `build_flags` in `platformio.ini`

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

## ✅ Door Node Features (Fully Implemented)

### Authentication System
- **R503 Fingerprint Sensor** with bi-color LED ring
- **Web Admin Panel** accessible via WiFi
- **QR Code** on display for easy admin access
- **127 fingerprint capacity** with username mapping
- **Audio feedback** for successful/failed authentication

### Display Modes
1. **STATUS Mode** (default):
   - Room occupancy grid (X/20)
   - Comfort score and level
   - Temperature & humidity
   - Next class from schedule
   - Web access QR code

2. **PASSWORD Mode** (admin-toggled or fingerprint-triggered):
   - Large room access PIN display
   - 30-second countdown timer
   - Web access QR code

### Arduino Nano Offload
- **DS1307 RTC** on Nano I2C for class schedule
- **RGB LED** on Nano PWM pins for room status
- **Buzzer** on Nano for audio feedback
- **UART communication** (9600 baud) to TTGO
- **Saves 5 GPIO pins** on TTGO for other features

### Web Interface
- **WiFi Station mode** (connects to existing network)
- **Admin authentication** with session management
- **Password display toggle** from web
- **Fingerprint enrollment** with live LED feedback
- **Fingerprint management** (list, delete)
- **Real-time status** display

See `DOOR_NODE_WIRING_GUIDE.md` and `DOOR_NODE_REQUIREMENTS.md` for complete details!

## 📄 License

Educational project for SOEN422 Final Project

## 👤 Author

David Carciente  
November 17, 2025

---

**🎉 Happy Building! Check out `WIRING_GUIDE.md` to get started!**
