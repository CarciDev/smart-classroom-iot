# Smart Classroom IoT System

> A comprehensive IoT solution for smart classroom management featuring biometric authentication, environmental monitoring, occupancy tracking, and cloud integration.

[![Demo Video](https://img.shields.io/badge/Demo-Video-red?style=for-the-badge&logo=googledrive)](https://drive.google.com/file/d/1vYx5Utw_36sQaV3EwN9uQ7Gh0sO0ghkl/view?usp=sharing)
[![Presentation](https://img.shields.io/badge/Presentation-PDF-blue?style=for-the-badge&logo=adobeacrobatreader)](SOEN422_FinalProjectPresentation.pdf)

---

## Overview

This project implements a **multi-node IoT system** designed for smart classroom environments. Built on the ESP32-based TTGO LoRa32 platform, the system consists of three interconnected devices communicating via LoRa wireless technology at 915 MHz.

**Course:** SOEN 422 - Embedded Systems
**Author:** David Carciente

---

## Demo & Documentation

- **[Demo Video](https://drive.google.com/file/d/1vYx5Utw_36sQaV3EwN9uQ7Gh0sO0ghkl/view?usp=sharing)** - Full system demonstration
- **[Project Presentation (PDF)](SOEN422_FinalProjectPresentation.pdf)** - Detailed technical presentation

---

## System Architecture

```
                                    LoRa 915MHz
    ┌──────────────────┐              │              ┌──────────────────┐
    │  Weather Station │──────────────┼──────────────│    Door Node     │
    │     (ESP32)      │              │              │     (ESP32)      │
    └──────────────────┘              │              └────────┬─────────┘
            │                         │                       │
    ┌───────┴───────┐                 │              ┌────────┴─────────┐
    │   Sensors     │                 │              │   Arduino Nano   │
    │ DHT22, PIR,   │                 │              │  RTC, RGB, Buzz  │
    │ Sound, E-Ink  │                 │              └──────────────────┘
    └───────────────┘                 │
                                      │              ┌──────────────────┐
    ┌──────────────────┐              │              │  Firebase Cloud  │
    │    Desk Node     │──────────────┘              │    Functions     │
    │     (ESP32)      │                             └──────────────────┘
    └──────────────────┘
```

### System Components

| Node | Purpose | Key Hardware |
|------|---------|--------------|
| **Door Node** | Access control & status display | R503 Fingerprint, E-Ink Display, Arduino Nano |
| **Weather Station** | Environmental monitoring | DHT22, PIR, Sound Sensor, E-Ink Display |
| **Desk Node** | Occupancy tracking | HC-SR04 Ultrasonic Sensor |

---

## Key Features

### Biometric Authentication (Door Node)
- **R503 Fingerprint Sensor** with 127-fingerprint capacity
- Bi-color LED ring for visual feedback (red/blue)
- Per-user fingerprint-to-username mapping
- Audio feedback via buzzer for authentication events

### Environmental Monitoring (Weather Station)
- **Real-time sensor readings** every 5 seconds
- **Comfort Score Algorithm** (0-100):
  - 40% Temperature (optimal: 20-23C)
  - 30% Humidity (optimal: 40-60%)
  - 20% Noise level (optimal: <60dB)
  - 10% Room activity (motion events)
- **Automatic fan control** with hysteresis

### Smart Display System
- **2.7" Tri-color E-Ink displays** (264x176px)
- Two display modes:
  - **STATUS Mode:** Occupancy grid, comfort score, next class, QR code
  - **PASSWORD Mode:** Room access PIN with countdown timer

### Web Administration Panel
- WiFi Access Point mode (SSID: `DoorNode_H967`)
- Session-based authentication
- Fingerprint enrollment/management interface
- Real-time room status display
- QR code generation for easy access

### Desk Occupancy Monitoring
- Ultrasonic distance-based occupancy detection
- Ergonomic posture categories:
  - Empty (>120cm)
  - Too Close (<40cm)
  - Optimal (40-70cm)
  - Too Far (>70cm)

### Cloud Integration
- **Firebase Realtime Database** for user management
- **Firebase Cloud Functions** for REST API:
  - User CRUD operations
  - Role-based access (admin/student)
  - API key authentication

### LoRa Wireless Communication
- Long-range node-to-node communication at 915 MHz
- Packet types: Status, Alert, Rating, Occupancy
- Checksum validation for data integrity

---

## Technology Stack

| Category | Technologies |
|----------|--------------|
| **Microcontroller** | ESP32 (TTGO LoRa32 v1.6.1), Arduino Nano |
| **Wireless** | LoRa (SX1276), WiFi (ESP32) |
| **Sensors** | DHT22, HC-SR501 PIR, KY-038 Sound, HC-SR04 Ultrasonic, R503 Fingerprint |
| **Display** | 2.7" Tri-color E-Ink (Adafruit EPD) |
| **Cloud** | Firebase Realtime Database, Cloud Functions |
| **Build System** | PlatformIO |
| **Languages** | C++, JavaScript (Node.js) |

---

## Project Structure

```
smart-classroom-iot/
├── src/
│   ├── main_door_node.cpp         # Door Node entry point
│   ├── main_weather_station.cpp   # Weather Station entry point
│   ├── main_desk_node.cpp         # Desk Node entry point
│   ├── DoorNode/                  # Modular Door Node components
│   │   ├── Auth/                  # Fingerprint authentication
│   │   ├── Display/               # E-Ink rendering modules
│   │   ├── Hardware/              # GPIO management
│   │   ├── Web/                   # Web server & admin panel
│   │   ├── Schedule/              # RTC & class scheduling
│   │   └── Utils/                 # Helper functions
│   ├── WeatherStation.cpp         # Weather Station implementation
│   ├── DeskNode.cpp               # Desk Node implementation
│   └── nano_rtc_rgb.cpp           # Arduino Nano firmware
├── include/
│   ├── DoorNode.h                 # Door Node orchestrator
│   ├── WeatherStation.h           # Weather Station interface
│   ├── DeskNode.h                 # Desk Node interface
│   ├── NanoController.h           # Nano UART interface
│   └── CommonTypes.h              # Shared data structures
├── door-cloud-function/           # Firebase Cloud Functions
│   └── functions/index.js         # REST API endpoints
├── data/
│   └── schedule.json              # Class schedule configuration
├── test/                          # Component test files
├── platformio.ini                 # Multi-environment build config
└── SOEN422_FinalProjectPresentation.pdf
```

---

## Hardware Setup

### Door Node Pinout (TTGO LoRa32)

| Component | GPIO | Description |
|-----------|------|-------------|
| E-Ink MOSI | 13 | Display data |
| E-Ink SCK | 4 | Display clock |
| E-Ink DC | 21 | Data/Command |
| E-Ink CS | 15 | Chip Select |
| E-Ink RST | 12 | Reset |
| E-Ink BUSY | 35 | Busy signal |
| Fingerprint RX | 39 | Sensor input |
| Fingerprint TX | 0 | Sensor output |
| Nano UART RX | 21 | From Nano |
| Nano UART TX | 22 | To Nano |

### Weather Station Pinout (TTGO LoRa32)

| Component | GPIO | Description |
|-----------|------|-------------|
| E-Ink | 13, 4, 14, 15, 12, 35 | Software SPI |
| DHT22 | 22 | Temp/Humidity (4.7k pullup) |
| PIR | 25 | Motion sensor |
| Sound | 36 | Analog input (ADC1) |
| Button Good | 34 | User rating (10k pullup) |
| Button Bad | 39 | User rating (10k pullup) |
| Buzzer | 2 | PWM output |
| Relay (Fan) | 0 | Fan control |

### Arduino Nano Integration

| Component | Pin | Description |
|-----------|-----|-------------|
| RTC SDA | A4 | DS1307 I2C |
| RTC SCL | A5 | DS1307 I2C |
| RGB LED | D9, D10, D11 | PWM outputs |
| Buzzer | D3 | Tone control |
| UART TX | D1 | To TTGO |
| UART RX | D0 | From TTGO |

---

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- TTGO LoRa32 v1.6.1 boards (3x)
- Arduino Nano
- Required sensors and components

### Build & Upload

```bash
# Clone the repository
git clone https://github.com/yourusername/smart-classroom-iot.git
cd smart-classroom-iot

# Build and upload Door Node
pio run -e door-node --target upload

# Build and upload Weather Station
pio run -e weather-station --target upload

# Build and upload Desk Node
pio run -e desk-node --target upload

# Build and upload Arduino Nano firmware
pio run -e nano --target upload
```

### Configuration

1. **Keys** - Copy `include/secrets.example.h` to `include/secrets.h` and
   `door-cloud-function/functions/.env.example` to `.env`, then fill in your
   TTN and admin keys. Both files are git-ignored.
2. **WiFi Settings** - Update credentials in Door Node code
3. **Firebase** - Configure your Firebase project
4. **Class Schedule** - Edit `data/schedule.json`

### Enable LoRa (Optional)

```ini
# In platformio.ini, add to build_flags:
build_flags = -D ENABLE_LORA
```

---

## Communication Protocols

### UART (Door Node <-> Nano)
- Baud rate: 9600
- Commands: `RGB:r,g,b\n`, `TIME:GET\n`, `BUZZ:freq,duration\n`

### LoRa Packet Structure
```cpp
struct WeatherPacket {
    uint8_t nodeId, packetType;
    float temperature, humidity;
    uint16_t noiseLevel;
    uint8_t motionCount, comfortScore, fanStatus;
    uint32_t timestamp;
    uint8_t checksum;
};
```

---

## Firebase Cloud Functions API

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/createUser` | POST | Create new user |
| `/getAllUsers` | GET | List all users |
| `/getUser` | GET | Get user by ID |
| `/updateUser` | POST | Update user data |
| `/deleteUser` | DELETE | Remove user |

**Authentication:** `X-Admin-API-Key` header required

---

## Software Architecture

The Door Node follows a modular architecture pattern:

```
DoorNode (Orchestrator)
├── HardwareManager      # GPIO handling
├── DisplayRenderer      # E-Ink display coordination
│   ├── PasswordDisplay  # PIN display mode
│   ├── StatusDisplay    # Room status mode
│   └── QRCodeGenerator  # QR code rendering
├── FingerprintAuth      # R503 sensor interface
├── WebServerManager     # WiFi & HTTP server
├── ScheduleManager      # RTC & class schedule
├── StateManager         # Room state tracking
└── Utilities
    ├── ComfortCalculator
    └── DisplayUtils
```

---

## Testing

The project includes 21 component-level test files:

```bash
# Run specific component test
pio test -e door-node -f test_fingerprint

# Available test files
test_dht22.cpp          # Temperature/humidity
test_eink.cpp           # Display rendering
test_pir.cpp            # Motion sensor
test_sound.cpp          # Sound sensor
test_fingerprint_*.cpp  # Biometric sensor
test_nano_*.cpp         # Nano communication
```

---

## Contributing

This project was developed as a final project for SOEN 422 (Embedded Systems). While it's primarily an academic project, suggestions and improvements are welcome.

---

## License

This project is for educational purposes. See the project presentation for full academic context.

---

## Acknowledgments

- Concordia University - SOEN 422 Course
- Adafruit for excellent sensor libraries
- RadioLib for LoRa communication
- Firebase for cloud infrastructure
