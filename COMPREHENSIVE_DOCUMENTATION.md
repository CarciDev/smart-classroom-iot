# SOEN422 Final Project - Smart Room Monitoring System
## Comprehensive Technical Documentation

**Author:** David Carciente
**Date:** November 2025
**Platform:** PlatformIO + Arduino Framework
**Primary Hardware:** TTGO LoRa32 v1.6.1 (ESP32), Arduino Nano (ATmega328P)

---

## Table of Contents

1. [Executive Summary](#executive-summary)
2. [System Architecture](#system-architecture)
3. [Features Overview](#features-overview)
4. [Hardware Components](#hardware-components)
5. [System Inputs and Outputs](#system-inputs-and-outputs)
6. [System Diagrams](#system-diagrams)
7. [Behavioral Specifications](#behavioral-specifications)
8. [Communication Protocols](#communication-protocols)
9. [Software Architecture](#software-architecture)
10. [Configuration and Setup](#configuration-and-setup)
11. [Data Structures](#data-structures)
12. [Build Environments](#build-environments)

---

## Executive Summary

The Smart Room Monitoring System is a sophisticated multi-node IoT platform designed for intelligent classroom management. The system comprises three primary node types working in concert to provide environmental monitoring, access control, biometric authentication, and occupancy tracking.

### Project Statistics
- **Total Source Files:** 73 (.h and .cpp files)
- **Total Lines of Code:** ~11,000+ (application code)
- **Modular Components:** 14 specialized modules for Door Node
- **Supported Nodes:** 3 types (Weather Station, Door Node, Desk Node)
- **Communication Protocols:** 4 (LoRa P2P, LoRaWAN, WiFi, UART)
- **Sensors:** 10+ types
- **Actuators:** 6 types

### Key Innovation
The system demonstrates advanced embedded systems design through:
- Modular architecture (reduced 1,400-line monolith to 280 lines + modules)
- Multi-protocol wireless communication (LoRa + WiFi)
- Hardware offloading to Arduino Nano (saves 5 GPIO pins on TTGO)
- Dual-mode display system (status/password modes)
- Real-time biometric authentication with web-based administration
- Automated climate control with comfort scoring algorithm

---

## System Architecture

### High-Level Overview

The system consists of three interconnected node types:

```
┌─────────────────────┐
│  WEATHER STATION    │
│  (TTGO LoRa32)      │
│                     │
│  • DHT11 Sensor     │
│  • PIR Motion       │
│  • Sound Sensor     │
│  • E-ink Display    │
│  • Fan Control      │
└──────────┬──────────┘
           │
           │ LoRa P2P
           │ 915 MHz
           ▼
┌─────────────────────┐         ┌─────────────────────┐
│    DOOR NODE        │◄────────┤  ARDUINO NANO       │
│  (TTGO LoRa32)      │  UART   │  (ATmega328P)       │
│                     │ 9600    │                     │
│  • R503 Fingerprint │         │  • DS1307 RTC       │
│  • E-ink Display    │         │  • RGB LED          │
│  • Web Server       │         │  • Buzzer           │
│  • LoRa Receiver    │         └─────────────────────┘
└──────────▲──────────┘
           │
           │ LoRa P2P
           │ 915 MHz
           │
┌──────────┴──────────┐
│    DESK NODE        │
│  (TTGO LoRa32)      │
│                     │
│  • HC-SR04 Sensor   │
│  • LoRa Transmitter │
└─────────────────────┘
```

### Network Topology

**Communication Modes:**
1. **LoRa Peer-to-Peer (P2P):**
   - Weather Station → Door Node (environmental data)
   - Desk Node → Door Node (occupancy data)
   - Guest Simulator → Door Node (notifications)

2. **LoRaWAN:**
   - Door Node → The Things Network (authentication requests)

3. **WiFi:**
   - Door Node → Web Clients (admin panel access)

4. **UART:**
   - TTGO ↔ Arduino Nano (RTC, LED, buzzer control)

### Node Responsibilities

| Node | Primary Functions | Communication Role |
|------|-------------------|-------------------|
| **Weather Station** | Environmental monitoring, comfort scoring, automatic climate control | Transmitter (LoRa P2P) |
| **Door Node** | Access control, biometric auth, status display, schedule management | Receiver (LoRa) + Server (WiFi) |
| **Desk Node** | Occupancy detection, ergonomic monitoring | Transmitter (LoRa P2P) |
| **Arduino Nano** | Real-time clock, RGB LED control, audio feedback | Slave (UART) |

---

## Features Overview

### Weather Station Features

#### 1. Environmental Monitoring
- **Temperature Tracking:** DHT11 sensor with ±2°C accuracy
- **Humidity Tracking:** DHT11 sensor with ±5% accuracy
- **Noise Level Measurement:** KY-038 analog sound sensor
- **Motion Activity Detection:** HC-SR501 PIR sensor
- **Continuous Sampling:** 5-second sensor read interval
- **Data Averaging:** 30-second rolling average for stability

#### 2. Comfort Score System
**Algorithm:** Weighted multi-factor calculation (0-100 scale)

| Factor | Weight | Optimal Range | Measurement |
|--------|--------|---------------|-------------|
| Temperature | 40% | 20-23°C | DHT11 |
| Humidity | 30% | 40-60% | DHT11 |
| Noise | 20% | <100 amplitude | Sound sensor |
| Activity | 10% | 2-5 events/15min | PIR motion |

**Score Classification:**
- 80-100: Excellent
- 60-79: Good
- 40-59: Fair
- 0-39: Poor

#### 3. Automatic Climate Control
**Fan Activation Conditions:**
- Temperature exceeds 24°C
- Comfort score drops below 60 (temperature-related)

**Fan Deactivation Conditions:**
- Temperature falls below 22°C (hysteresis)
- Room vacant for >30 minutes (energy saving)
- Optimal conditions achieved

**Implementation:** Relay module controlling external fan (isolated control circuit)

#### 4. User Feedback System
- **Dual-button interface:** Good (GPIO 34) / Bad (GPIO 39)
- **Interrupt-driven:** Non-blocking, real-time response
- **Debouncing:** 200ms hardware + software debounce
- **Audio confirmation:** Buzzer chirp on button press
- **Data retention:** Circular buffer storing last 10 ratings
- **Usage tracking:** Timestamp for each rating event

#### 5. E-Ink Display (2.7" Tri-color)
**Update Interval:** 60 seconds (configurable)

**Display Elements:**
- Header bar (black background): "E-Ink Display - Weather Station"
- Large temperature reading (size 3 font)
- Large humidity reading (size 3 font)
- Comfort score with classification text
- Motion activity indicator
- Call-to-action: "Kindly Leave a Rating!"
- Button labels in bordered boxes (GOOD! / BAD!)

**Display Technology:**
- Resolution: 264x176 pixels
- Colors: Black, Red, White
- Refresh time: ~15 seconds (blocking operation)
- Driver: Adafruit EPD (IL0373 controller)

#### 6. LoRa Communication
**Transmission Interval:** 30 seconds

**Packet Contents:**
- Node ID (identifier: 1)
- Packet type (status/alert/rating)
- Temperature (float, °C)
- Humidity (float, %)
- Noise level (uint16_t, amplitude)
- Motion count (uint8_t, events in 15-min window)
- Comfort score (uint8_t, 0-100)
- Fan status (uint8_t, 0=OFF, 1=ON)
- Timestamp (uint32_t, Unix time)
- Checksum (uint8_t, XOR validation)

**Total Packet Size:** 21 bytes (packed structure)

**Radio Configuration:**
- Frequency: 915 MHz (US), configurable for 868 MHz (EU) or 433 MHz (Asia)
- Spreading Factor: 9
- Bandwidth: 125 kHz
- Coding Rate: 7
- Sync Word: 0x12
- TX Power: 17 dBm
- Modulation: LoRa

---

### Door Node Features

#### 1. Biometric Authentication System
**Hardware:** R503 Optical Fingerprint Sensor

**Specifications:**
- Capacity: 127 fingerprint templates
- Scan time: <1 second
- False Acceptance Rate (FAR): <0.001%
- False Rejection Rate (FRR): <1%
- Interface: UART (9600 baud)
- LED indicator: Bi-color ring (Red/Blue)

**Authentication Flow:**
```
User places finger → Sensor detects → Scan image →
Match against database → Result (1-127 or FAIL) →
Audio feedback → Display response
```

**Features:**
- Non-blocking fingerprint checking (continuous polling)
- Username mapping (ID → name, stored in memory)
- Audio feedback via Arduino Nano buzzer:
  - Success: Two short beeps (high pitch)
  - Failure: Single long beep (low pitch)
- Visual feedback via LED ring:
  - Scanning: Blue breathing
  - Success: Green flash
  - Failure: Red flash
- Triggers password display mode on successful auth

#### 2. Display System (Dual-Mode)

**MODE 1: STATUS (Default)**

*Displays:*
- Room ID (e.g., "H967")
- Occupancy grid: "X/20 Desks Occupied"
- Comfort level: "Excellent/Good/Fair/Poor" (colored text)
- Comfort score: "85/100"
- Temperature: "23.5°C"
- Humidity: "55%"
- Next class: "SOEN 422 Lab @ 2:30 PM"
- Door status: "Open" or "Closed" (if reed switch present)
- Data age: "Updated 5s ago"
- QR code: Web server URL (bottom-right)

*Update Triggers:*
- Every 45 seconds (automatic refresh)
- LoRa packet received (new occupancy/weather data)
- Fingerprint authentication (switch to PASSWORD mode)
- Schedule change (new class starting)
- Notification received

**MODE 2: PASSWORD**

*Displays:*
- Large 6-digit PIN (size 4 font)
- Instructions: "Enter PIN to access room"
- Countdown timer: "30 seconds remaining"
- QR code: Web server URL

*Activation:*
- Admin toggle via web interface
- Successful fingerprint authentication
- Manual button press (if configured)

*Auto-Return:*
- After 30 seconds, returns to STATUS mode

#### 3. Web-Based Administration Panel

**Network Configuration:**
- Mode: WiFi Station (connects to existing network)
- SSID: "phone" (configurable in code)
- Password: "carci707" (configurable in code)
- IP Address: Assigned by DHCP (displayed on serial monitor)
- Server Port: 80 (HTTP)

**Authentication:**
- Session-based (cookie: "session_token")
- Two user roles:
  - **Admin:** Full control (user: "admin", pass: "admin")
  - **Student:** Limited view (user: "student", pass: "student")

**Admin Routes:**

| Route | Method | Description | Auth Required |
|-------|--------|-------------|---------------|
| `/` | GET | Root (redirects to login) | No |
| `/login` | POST | User authentication | No |
| `/admin` | GET | Admin dashboard (HTML page) | Yes |
| `/auth-check` | GET | Check session status | No |
| `/toggle` | POST | Toggle password display mode | Admin |
| `/enroll` | POST | Start fingerprint enrollment | Admin |
| `/delete` | POST | Delete single fingerprint | Admin |
| `/deleteAll` | POST | Clear all fingerprints | Admin |
| `/list` | GET | List all enrolled fingerprints | Admin |
| `/nextFpId` | GET | Get next available fingerprint ID | Admin |
| `/notifications` | GET | Get notification log (JSON) | Student |
| `/dismissNotification` | POST | Dismiss active notification | Admin |
| `/getPassword` | GET | Retrieve current door password | Admin |
| `/setPassword` | POST | Update door password | Admin |
| `/logout` | GET | Clear session, return to login | Yes |

**Web Interface Features:**
- Responsive HTML (renders on mobile/desktop)
- Live fingerprint enrollment feedback
- Real-time room status display
- Notification log viewer
- Password management (CRUD operations)
- Session timeout (auto-logout after inactivity)

**QR Code Integration:**
- Generated on TTGO e-ink display
- Format: URL string (e.g., "http://192.168.1.123")
- Version: QR Code Version 2
- Error correction: Medium level
- Size: 50x50 pixels (bottom-right corner of display)
- Updates when IP address changes

#### 4. Arduino Nano Hardware Offload

**Why Offload?**
- TTGO LoRa32 has limited GPIO pins
- DS1307 RTC requires 2 I2C pins (GPIO 21/22)
- RGB LED requires 3 PWM pins
- Buzzer requires 1 PWM pin
- **Total saved:** 5 GPIO pins on TTGO

**Offloaded Functions:**

**A. Real-Time Clock (DS1307)**
- I2C interface on Nano (pins A4/A5)
- Battery backup for time persistence
- Accuracy: ±2 minutes/month
- Commands via UART:
  - `TIME:GET` → Returns formatted time
  - `TIME:UNIX` → Returns Unix timestamp
  - `TIME:SET,<timestamp>` → Sets RTC time

**B. RGB LED Control**
- Pins: D9 (Red), D10 (Green), D11 (Blue)
- PWM resolution: 8-bit (0-255 per channel)
- Current limiting: 220Ω resistors per channel
- Common cathode configuration
- Commands via UART:
  - `RGB:R,G,B` → Set RGB values (e.g., "RGB:255,0,0" for red)

**C. Buzzer Control**
- Pin: D8 (PWM output)
- Type: Passive buzzer (requires frequency generation)
- Frequency range: 20-20,000 Hz
- Duration range: 1-10,000 ms
- Commands via UART:
  - `BUZZ:FREQ,DUR` → Play tone (e.g., "BUZZ:2000,500")
  - `BUZZ:OFF` → Stop buzzer

**D. UART Communication Protocol**

*Physical Connection:*
- TTGO GPIO 22 (TX) → Nano D0 (RX)
- TTGO GPIO 21 (RX) ← Nano D1 (TX)
- Common ground
- Baud rate: 9600
- Format: 8N1 (8 data bits, no parity, 1 stop bit)

*Command Format:*
```
COMMAND:PARAM1,PARAM2\n
```

*Response Format:*
```
OK
OK:data
ERROR:message
```

*Error Handling:*
- 1-second timeout for responses
- Retry logic for critical commands
- Health check via `PING` command
- Nano responds `PONG` if operational

#### 5. Schedule Management

**Data Source:** Firebase Cloud Functions (with fallback)

**Firebase Integration:**
- Endpoint: `https://us-central1-<project-id>.cloudfunctions.net/getSchedule`
- Method: GET
- Authentication: API key
- Response format: JSON array of ScheduleEntry objects

**Fallback Schedule:**
- Hardcoded in code (array of ScheduleEntry structs)
- Used when WiFi/Firebase unavailable
- Example schedule:
  ```cpp
  {1, 14, 30, 120, "SOEN 422 Lab", "Dr. Smith"},  // Monday 2:30 PM, 2 hours
  {3, 10, 0, 90, "COMP 346 Lecture", "Dr. Jones"}, // Wednesday 10:00 AM, 90 min
  ```

**Schedule Structure:**
```cpp
struct ScheduleEntry {
    uint8_t dayOfWeek;   // 1=Monday, 7=Sunday
    uint8_t hour;        // 0-23
    uint8_t minute;      // 0-59
    uint8_t duration;    // Minutes
    char courseName[32];
    char instructor[32];
};
```

**Next Class Calculation:**
- RTC provides current time (via Nano UART)
- Algorithm finds next future class entry
- Handles day-of-week wraparound
- Displays: "SOEN 422 Lab @ 2:30 PM" (or "No classes today")

**Room State Determination:**
```
If current_time within [class_start, class_start + duration]:
    Room State = IN_SESSION (Blue LED)
Else if occupancy > 0:
    Room State = OCCUPIED (Yellow LED)
Else:
    Room State = AVAILABLE (Green LED)
```

#### 6. Notification System

**Source:** LoRa NotificationPacket from Guest Simulator

**Packet Structure:**
```cpp
struct NotificationPacket {
    uint8_t packetType;         // PKT_TYPE_ALERT (1)
    uint8_t notificationType;   // NOTIF_WARNING (0) or NOTIF_ALERT (1)
    char password[16];          // "secret123"
    char message[64];           // Alert text
    uint32_t timestamp;
    uint8_t checksum;
};
```

**Authentication:**
- Notifications require password match ("secret123")
- Invalid password → packet rejected
- Prevents spam/unauthorized alerts

**Notification Types:**

| Type | LED Behavior | Severity |
|------|--------------|----------|
| **WARNING** | Solid Yellow | Low priority |
| **ALERT** | Flashing Red/Orange/White | High priority |

**Notification Log:**
- Capacity: 20 entries (circular buffer)
- Each entry contains:
  - Type (WARNING/ALERT)
  - Message (up to 64 characters)
  - Timestamp (Unix time)
  - Active flag (currently displayed)
- Accessible via web interface (`/notifications` route)
- Admin can dismiss via fingerprint authentication

**Display Integration:**
- Active notification appears on STATUS mode display
- Message shown above QR code
- "⚠ WARNING:" or "🚨 ALERT:" prefix
- Dismissal clears active flag, removes from display

#### 7. Password Management

**Storage:** NVS (Non-Volatile Storage) on ESP32

**Configuration:**
- Namespace: "door_security"
- Key: "door_pwd"
- Format: 6-digit PIN (000000-999999)
- Default: "123456"

**Operations:**
- **Create:** Initialize NVS with default password
- **Read:** Retrieve password for display
- **Update:** Admin sets new password via web interface
- **Delete:** Clear password (resets to default)

**Validation:**
- Password must be exactly 6 digits
- Only numeric characters allowed
- No special characters or letters
- Admin-only write access (students can view in PASSWORD mode)

**Use Cases:**
- Room access control (physical door lock, not implemented in prototype)
- Alternative to fingerprint authentication
- Guest access (temporary visitors)

#### 8. Occupancy Tracking

**Data Source:** LoRa OccupancyPacket from Desk Nodes

**Packet Structure:**
```cpp
struct OccupancyPacket {
    uint8_t packetType;      // PKT_TYPE_OCCUPANCY (3)
    uint8_t deskId;          // 1-255
    uint8_t occupied;        // 0=empty, 1=occupied
    float distance;          // Current distance (cm)
    uint8_t ergonomicState;  // 0=empty, 1=too close, 2=optimal, 3=too far
    uint32_t timestamp;
    uint8_t checksum;
};
```

**Tracking:**
- **Capacity:** 20 desks (configurable via MAX_OCCUPANCY)
- **Desk ID:** Unique identifier per desk (1-20)
- **State:** Binary occupancy (0 or 1)
- **Refresh Rate:** Updated every 10 seconds (from desk nodes)
- **Aging:** Desk marked vacant if no update for >60 seconds

**Display:**
- Occupancy count: "12/20 Desks Occupied"
- Visual grid representation (future enhancement)
- Color-coded by comfort level

**Integration:**
- Used for room state determination
- Triggers display refresh
- Logged for analytics (future enhancement)

---

### Desk Node Features

#### 1. Occupancy Detection

**Sensor:** HC-SR04 Ultrasonic Distance Sensor

**Specifications:**
- Range: 2-400 cm
- Accuracy: ±3 mm
- Beam angle: 15°
- Operating voltage: 5V
- Interface: Digital (TRIG/ECHO)

**Wiring:**
- TRIG: GPIO 25 (output, triggers measurement)
- ECHO: GPIO 36 (input-only, receives pulse)
- VCC: 5V (from TTGO VIN)
- GND: Common ground

**Measurement Process:**
1. Send 10µs HIGH pulse to TRIG
2. Sensor emits 8x 40kHz ultrasonic pulses
3. Wait for ECHO pin to go HIGH
4. Measure ECHO pulse width (time-of-flight)
5. Calculate distance: `distance = (duration * 0.0343) / 2`

**Averaging:**
- 5 samples taken per measurement
- Outliers rejected (>20% deviation)
- Median value used for accuracy

**Distance Categories:**

| Category | Range | Meaning | LED Color (future) |
|----------|-------|---------|-------------------|
| EMPTY | >120 cm | No person detected | None |
| TOO_CLOSE | <40 cm | Poor posture (leaning too close) | Red |
| OPTIMAL | 40-70 cm | Healthy ergonomic distance | Green |
| TOO_FAR | 70-120 cm | Suboptimal (too far from screen) | Blue |

**Occupancy Logic:**
```cpp
if (distance <= 120 cm):
    desk is OCCUPIED
    ergonomicState = categorize(distance)
else:
    desk is EMPTY
    ergonomicState = EMPTY
```

#### 2. Ergonomic Monitoring

**Purpose:** Encourage healthy posture and desk ergonomics

**Thresholds:**
- **Too Close:** Distance < 40 cm
  - Risk: Eye strain, neck pain
  - Feedback: Audio warning (future enhancement)

- **Optimal:** 40-70 cm
  - Recommended arm's length distance
  - No feedback (neutral state)

- **Too Far:** 70-120 cm
  - Suboptimal but acceptable
  - Feedback: Visual indicator (future)

**Bad Posture Warning:**
- If TOO_CLOSE state persists for >30 seconds
- Buzzer chirp every 30 seconds (reminder)
- Resets when user adjusts to OPTIMAL

**Data Logging:**
- Timestamp of state changes
- Duration in each ergonomic state
- Transmitted in OccupancyPacket for analytics

#### 3. LoRa Transmission

**Interval:** Every 10 seconds

**Packet Format:** OccupancyPacket (16 bytes, see above)

**Radio Configuration:**
- Same as Weather Station (915 MHz, SF9, BW125, CR7)
- TX power: 14 dBm (lower than weather station)
- Sync word: 0x12 (matches other nodes)

**Transmission Logic:**
```cpp
void loop() {
    // Read sensor every 500ms
    if (currentMillis - lastReadTime >= SENSOR_READ_INTERVAL) {
        distance = readUltrasonic();
        occupancy = categorizeOccupancy(distance);
        ergonomicState = categorizeErgonomics(distance);
    }

    // Transmit every 10 seconds
    if (currentMillis - lastTransmitTime >= LORA_TRANSMIT_INTERVAL) {
        sendOccupancyPacket(deskId, occupancy, distance, ergonomicState);
    }
}
```

**Power Optimization:**
- LoRa radio in standby between transmissions
- Deep sleep during sensor read intervals (future enhancement)
- Estimated battery life: ~48 hours on 3.7V 2000mAh LiPo

---

## Hardware Components

### Inventory Summary

#### Sensors (Total: 10)

| # | Sensor | Quantity | Node | Purpose | Interface | Accuracy |
|---|--------|----------|------|---------|-----------|----------|
| 1 | DHT11 | 1 | Weather | Temp/Humidity | Digital (1-wire) | ±2°C, ±5% RH |
| 2 | HC-SR501 PIR | 1 | Weather | Motion detection | Digital (HIGH/LOW) | 7m range, 120° |
| 3 | KY-038 Sound | 1 | Weather | Noise level | Analog (ADC) | Adjustable sensitivity |
| 4 | Button | 2 | Weather | User feedback | Digital input | Manual |
| 5 | HC-SR04 Ultrasonic | 1 | Desk | Distance measurement | Digital (TRIG/ECHO) | ±3mm |
| 6 | R503 Fingerprint | 1 | Door | Biometric auth | UART (9600 baud) | FAR <0.001% |
| 7 | Reed Switch | 1 | Door (optional) | Door open/close | Digital input | Magnetic |
| 8 | DS1307 RTC | 1 | Nano | Real-time clock | I2C (A4/A5) | ±2 min/month |

**Total Sensors: 8 types, 10 physical units**

#### Actuators (Total: 6)

| # | Actuator | Quantity | Node | Purpose | Interface | Specifications |
|---|----------|----------|------|---------|-----------|----------------|
| 1 | E-ink Display 2.7" | 2 | Weather, Door | Visual output | Software SPI | 264x176, tri-color |
| 2 | Relay Module | 1 | Weather | Fan control | Digital output | 10A, 250VAC |
| 3 | RGB LED | 1 | Nano | Room status | PWM (3 channels) | Common cathode |
| 4 | Passive Buzzer | 1 | Nano | Audio feedback | PWM (tone) | 20-20kHz |
| 5 | R503 LED Ring | 1 | Door | Visual auth feedback | Built-in (sensor) | Red/Blue bi-color |
| 6 | Status LED | 3 | All nodes | System status | Digital output | Onboard (GPIO 2) |

**Total Actuators: 6 types, 9 physical units**

#### Microcontrollers (Total: 4)

| # | Microcontroller | Quantity | Purpose | Specs |
|---|-----------------|----------|---------|-------|
| 1 | TTGO LoRa32 v1.6.1 | 3 | Main controller (Weather, Door, Desk) | ESP32, SX1276/78, WiFi+BT, 4MB Flash |
| 2 | Arduino Nano | 1 | RTC/LED/Buzzer offload | ATmega328P, 32KB Flash, 2KB RAM |

**Total Microcontrollers: 2 types, 4 units**

#### Communication Modules

| # | Module | Quantity | Purpose | Specifications |
|---|--------|----------|---------|----------------|
| 1 | SX1276/SX1278 LoRa | 3 | Wireless communication | Built-in to TTGO, 915MHz, SF7-12 |
| 2 | ESP32 WiFi | 1 | Web server (Door Node) | 802.11 b/g/n, Station mode |

---

### GPIO Pin Allocation

#### TTGO LoRa32 - Weather Station

| GPIO | Function | Direction | Notes |
|------|----------|-----------|-------|
| 0 | Relay (Fan) | Output | BOOT pin, external pullup |
| 2 | Status LED | Output | Onboard LED |
| 4 | E-ink SCK | Output | Software SPI |
| 12 | E-ink RST | Output | Display reset |
| 13 | E-ink MOSI | Output | Software SPI |
| 14 | E-ink DC | Output | Data/Command select |
| 15 | E-ink CS | Output | Chip select |
| 22 | DHT11 Data | Input/Output | 1-wire, needs 4.7kΩ pullup |
| 25 | PIR Sensor | Input | Interrupt (RISING) |
| 34 | Button GOOD | Input | Input-only, needs 10kΩ pullup |
| 35 | E-ink BUSY | Input | Input-only |
| 36 | Sound Sensor | Input | Input-only, ADC1_CH0 |
| 39 | Button BAD | Input | Input-only, needs 10kΩ pullup |

**Reserved (LoRa - built-in):** GPIO 5, 18, 19, 23, 26, 27

#### TTGO LoRa32 - Door Node

| GPIO | Function | Direction | Notes |
|------|----------|-----------|-------|
| 0 | Fingerprint TX | Output | UART2, conflicts with BOOT |
| 2 | Status LED | Output | Onboard LED |
| 4 | E-ink SCK | Output | Software SPI |
| 12 | E-ink RST | Output | Display reset |
| 13 | E-ink MOSI | Output | Software SPI |
| 14 | E-ink DC | Output | Data/Command select |
| 15 | E-ink CS | Output | Chip select |
| 21 | Nano RX | Input | UART to Nano (TX from Nano) |
| 22 | Nano TX | Output | UART to Nano (RX to Nano) |
| 34 | Reed Switch (optional) | Input | Input-only, door sensor |
| 35 | E-ink BUSY | Input | Input-only |
| 39 | Fingerprint RX | Input | Input-only, UART2 |

**Reserved (LoRa - when enabled):** GPIO 5, 18, 19, 23, 26, 27

#### TTGO LoRa32 - Desk Node

| GPIO | Function | Direction | Notes |
|------|----------|-----------|-------|
| 25 | HC-SR04 TRIG | Output | Trigger ultrasonic pulse |
| 36 | HC-SR04 ECHO | Input | Input-only, echo receive |

**Reserved (LoRa - always enabled):** GPIO 5, 18, 19, 23, 26, 27

#### Arduino Nano

| Pin | Function | Direction | Notes |
|-----|----------|-----------|-------|
| D0 | UART RX | Input | From TTGO GPIO 22 |
| D1 | UART TX | Output | To TTGO GPIO 21 |
| D8 | Buzzer | Output | PWM, passive buzzer |
| D9 | RGB LED Red | Output | PWM, 220Ω resistor |
| D10 | RGB LED Green | Output | PWM, 220Ω resistor |
| D11 | RGB LED Blue | Output | PWM, 220Ω resistor |
| A4 | RTC SDA | I2C | DS1307 I2C data |
| A5 | RTC SCL | I2C | DS1307 I2C clock |

---

## System Inputs and Outputs

### Inputs (Environmental → System)

#### Analog Inputs (ADC)

| Input | Source | Range | Resolution | Sampling Rate | Node |
|-------|--------|-------|------------|---------------|------|
| Noise Level | KY-038 | 0-4095 | 12-bit | 5s | Weather |
| Distance | HC-SR04 | 2-400 cm | ~3mm | 0.5s | Desk |

#### Digital Inputs

| Input | Source | Type | Trigger | Debounce | Node |
|-------|--------|------|---------|----------|------|
| Motion | PIR | HIGH/LOW | RISING edge | Hardware | Weather |
| Button GOOD | Tactile switch | HIGH/LOW | FALLING edge | 200ms | Weather |
| Button BAD | Tactile switch | HIGH/LOW | FALLING edge | 200ms | Weather |
| Door State | Reed switch | HIGH/LOW | CHANGE | 50ms | Door |
| Fingerprint | R503 sensor | UART data | Data available | N/A | Door |

#### Temperature/Humidity Input

| Input | Sensor | Range | Accuracy | Sampling | Node |
|-------|--------|-------|----------|----------|------|
| Temperature | DHT11 | 0-50°C | ±2°C | 5s | Weather |
| Humidity | DHT11 | 20-90% | ±5% | 5s | Weather |

#### Time Input

| Input | Source | Interface | Format | Accuracy | Node |
|-------|--------|-----------|--------|----------|------|
| Date/Time | DS1307 RTC | I2C (via Nano UART) | YYYY-MM-DD HH:MM:SS | ±2 min/month | Door |

#### Wireless Inputs (LoRa Reception)

| Input | Source | Packet Type | Size | Rate | Node |
|-------|--------|-------------|------|------|------|
| Weather Data | Weather Station | WeatherPacket | 21 bytes | 30s | Door |
| Occupancy Data | Desk Nodes | OccupancyPacket | 16 bytes | 10s | Door |
| Notifications | Guest Simulator | NotificationPacket | 87 bytes | On-demand | Door |

#### Network Inputs (WiFi)

| Input | Source | Protocol | Port | Node |
|-------|--------|----------|------|------|
| HTTP Requests | Web clients | HTTP/1.1 | 80 | Door |
| Firebase Data | Cloud Functions | HTTPS | 443 | Door |

---

### Outputs (System → Environment)

#### Visual Outputs

| Output | Device | Type | Update Rate | Resolution | Node |
|--------|--------|------|-------------|------------|------|
| Status Display | E-ink 2.7" | Graphical | 60s (Weather), 45s (Door) | 264x176 | Weather, Door |
| Room Status | RGB LED | Color | Real-time | 24-bit color | Door (via Nano) |
| Auth Feedback | R503 LED | Bi-color | On auth event | Red/Blue | Door |
| System Status | Onboard LED | Binary | Real-time | ON/OFF | All nodes |

**E-ink Display Modes:**
- **Weather Station:** Temperature, humidity, comfort score, rating prompt
- **Door Node (STATUS):** Occupancy, comfort, schedule, QR code
- **Door Node (PASSWORD):** 6-digit PIN, countdown timer, QR code

**RGB LED Color Codes:**
- Green: Room available
- Blue: Class in session
- Yellow: Room occupied (no class)
- Red (slow blink): No signal from sensors
- Red/Orange/White (flash): Alert notification

#### Audio Outputs

| Output | Device | Type | Frequency Range | Duration | Node |
|--------|--------|------|-----------------|----------|------|
| Feedback Tones | Passive buzzer | PWM tone | 20-20kHz | 100-2000ms | Door (via Nano) |

**Tone Patterns:**
- Button press: Single chirp (2kHz, 100ms)
- Fingerprint success: Two beeps (2.5kHz, 150ms each)
- Fingerprint failure: Long beep (1kHz, 500ms)
- Posture warning: Reminder chirp (2kHz, 200ms)

#### Electromechanical Outputs

| Output | Device | Type | Switching | Power Rating | Node |
|--------|--------|------|-----------|--------------|------|
| Fan Control | Relay module | SPDT | Active-high | 10A @ 250VAC | Weather |

**Fan Control Logic:**
```
IF temperature > 24°C OR comfort_score < 60:
    Fan = ON
ELIF temperature < 22°C OR room_empty > 30min:
    Fan = OFF
```

#### Wireless Outputs (LoRa Transmission)

| Output | Destination | Packet Type | Size | Rate | Node |
|--------|-------------|-------------|------|------|------|
| Weather Status | Door Node | WeatherPacket | 21 bytes | 30s | Weather |
| Occupancy Status | Door Node | OccupancyPacket | 16 bytes | 10s | Desk |
| Auth Requests | TTN Gateway | LoRaWAN Join/Uplink | Variable | On-demand | Door |

#### Network Outputs (WiFi)

| Output | Destination | Protocol | Content-Type | Node |
|--------|-------------|----------|--------------|------|
| HTTP Responses | Web clients | HTTP/1.1 | text/html, application/json | Door |

**Response Types:**
- HTML pages (login, admin dashboard)
- JSON data (fingerprint list, notifications, room status)
- Session cookies (authentication tokens)

#### Serial Outputs (Debugging)

| Output | Destination | Baud Rate | Content | Node |
|--------|-------------|-----------|---------|------|
| Debug logs | Serial monitor | 115200 | ASCII text | Weather, Door, Desk |
| Nano commands | Arduino Nano | 9600 | ASCII commands | Door |

---

## System Diagrams

### Physical Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────────────┐
│                         SMART ROOM MONITORING SYSTEM                     │
│                                                                          │
│  ┌───────────────────────┐                 ┌──────────────────────────┐ │
│  │   WEATHER STATION     │                 │      DOOR NODE           │ │
│  │   (TTGO LoRa32)       │                 │   (TTGO LoRa32)          │ │
│  │                       │                 │                          │ │
│  │  Sensors:             │    LoRa P2P     │  Peripherals:            │ │
│  │  ├─ DHT11             │    915 MHz      │  ├─ R503 Fingerprint    │ │
│  │  ├─ PIR Motion        │◄───────────────►│  ├─ E-ink Display       │ │
│  │  ├─ Sound (KY-038)    │    30s updates  │  ├─ WiFi AP             │ │
│  │  ├─ Button GOOD       │                 │  └─ Reed Switch         │ │
│  │  └─ Button BAD        │                 │                          │ │
│  │                       │                 │      ▲         ▲         │ │
│  │  Actuators:           │                 │      │         │         │ │
│  │  ├─ E-ink Display     │                 │      │ UART    │ WiFi   │ │
│  │  ├─ Relay → Fan       │                 │      │ 9600    │ HTTP   │ │
│  │  └─ Status LED        │                 │      │         │         │ │
│  └───────────────────────┘                 │      ▼         ▼         │ │
│                                             │  ┌────────┐ ┌─────────┐ │ │
│                                             │  │ Arduino│ │ Admin   │ │ │
│                                             │  │  Nano  │ │ Panel   │ │ │
│  ┌───────────────────────┐                 │  │        │ │ (Web)   │ │ │
│  │     DESK NODE         │                 │  │ RTC    │ │         │ │ │
│  │   (TTGO LoRa32)       │                 │  │ RGB LED│ │ QR Code │ │ │
│  │                       │    LoRa P2P     │  │ Buzzer │ │ Access  │ │ │
│  │  Sensor:              │    915 MHz      │  └────────┘ └─────────┘ │ │
│  │  └─ HC-SR04           │◄───────────────►│                          │ │
│  │     Ultrasonic        │    10s updates  └──────────────────────────┘ │
│  │                       │                                               │
│  │  LoRa Radio           │                                               │
│  └───────────────────────┘                                               │
│                                                                          │
│  ┌───────────────────────┐                                              │
│  │  GUEST SIMULATOR      │                                              │
│  │   (TTGO LoRa32)       │    LoRa P2P                                  │
│  │                       │    915 MHz                                   │
│  │  Button → Notification├─────────────────────────────────────────────►│
│  │  Packet Generator     │    On-demand                                 │
│  └───────────────────────┘                                              │
│                                                                          │
│  ┌───────────────────────────────────────────────────────────────────┐  │
│  │                    CLOUD INFRASTRUCTURE                            │  │
│  │                                                                    │  │
│  │  ┌─────────────────┐           ┌─────────────────────────┐       │  │
│  │  │  Firebase       │   HTTPS   │  The Things Network     │       │  │
│  │  │  Cloud Functions│◄──────────┤  (LoRaWAN Gateway)      │       │  │
│  │  │                 │           │                         │       │  │
│  │  │ • getSchedule() │           │  LoRaWAN Uplink         │       │  │
│  │  │ • createUser()  │           │  (when LoRaWAN enabled) │       │  │
│  │  │ • updateUser()  │           │                         │       │  │
│  │  └─────────────────┘           └─────────────────────────┘       │  │
│  └───────────────────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────────────────┘
```

### Data Flow Diagram

```
┌─────────────────────────────────────────────────────────────────────────┐
│                            DATA FLOW OVERVIEW                            │
└─────────────────────────────────────────────────────────────────────────┘

WEATHER STATION:
┌─────────┐      ┌──────────┐      ┌──────────┐      ┌─────────┐
│ Sensors ├─────►│  Sample  ├─────►│ Compute  ├─────►│ Display │
│ DHT11   │ 5s   │ & Average│ 30s  │ Comfort  │ 60s  │ E-ink   │
│ PIR     │      │          │      │ Score    │      │         │
│ Sound   │      │          │      │          │      │         │
└─────────┘      └──────────┘      └────┬─────┘      └─────────┘
                                        │
                                        │ 40% Temp
                                        │ 30% Humidity
                                        │ 20% Noise
                                        │ 10% Activity
                                        ▼
                                   ┌─────────┐
                                   │ Control │
                                   │  Fan    │
                                   │ (Relay) │
                                   └─────────┘
                                        │
                                        │ 30s
                                        ▼
                                   ┌─────────┐
                                   │  LoRa   │
                                   │ Packet  │
                                   │   TX    │
                                   └────┬────┘
                                        │
                                        └──────────────┐
                                                       │
DESK NODE:                                             │
┌──────────┐     ┌──────────┐     ┌─────────┐         │
│ HC-SR04  ├────►│ Distance ├────►│  LoRa   │         │
│Ultrasonic│ 0.5s│Categorize│ 10s │ Packet  ├─────────┤
│          │     │          │     │   TX    │         │
└──────────┘     └──────────┘     └─────────┘         │
                                                       │
GUEST SIMULATOR:                                       │
┌──────────┐     ┌──────────┐                         │
│  Button  ├────►│  LoRa    │                         │
│  Press   │     │Notification─────────────────────────┤
│          │     │ Packet TX│                         │
└──────────┘     └──────────┘                         │
                                                       │
                                                       ▼
DOOR NODE:                                        ┌─────────┐
┌──────────┐     ┌──────────┐     ┌─────────┐   │  LoRa   │
│Fingerprint────►│  Auth    ├────►│ Display │◄──┤ Packet  │
│  R503    │     │  Check   │     │  Mode   │   │   RX    │
│          │     │          │     │ Toggle  │   │         │
└──────────┘     └──────────┘     └────┬────┘   └─────────┘
                                       │              ▲
                        ┌──────────────┼──────────────┤
                        │              │              │
                        ▼              ▼              │
                   ┌─────────┐   ┌─────────┐    ┌─────────┐
                   │  Nano   │   │   Web   │    │Occupancy│
                   │ Control │   │  Admin  │    │ Counter │
                   │         │   │  Panel  │    │         │
                   │ RGB LED │   │         │    │  20 max │
                   │  Buzzer │   │ WiFi AP │    └─────────┘
                   │   RTC   │   └─────────┘
                   └─────────┘         │
                        ▲              │
                        │ UART         │ HTTPS
                        │ 9600         │
                        │              ▼
                        │         ┌─────────┐
                        └─────────┤Firebase │
                                  │Schedule │
                                  │  Users  │
                                  └─────────┘
```

### State Machine Diagram - Door Node Display

```
┌─────────────────────────────────────────────────────────────────┐
│               DOOR NODE DISPLAY STATE MACHINE                   │
└─────────────────────────────────────────────────────────────────┘

                    ┌─────────────────┐
                    │  SYSTEM BOOT    │
                    └────────┬────────┘
                             │
                             │ Initialize
                             ▼
                    ┌─────────────────┐
         ┌──────────┤  STATUS MODE    │◄──────────┐
         │          │  (Default)      │           │
         │          │                 │           │
         │          │ Display:        │           │
         │          │ • Occupancy     │           │
         │          │ • Comfort       │           │
         │          │ • Schedule      │           │
         │          │ • QR Code       │           │
         │          └────────┬────────┘           │
         │                   │                    │
         │ 30s timeout       │ Fingerprint        │ Admin
         │ OR                │ Detected           │ Toggle
         │ Admin             │ OR                 │ OFF
         │ Toggle OFF        │ Admin Toggle ON    │
         │                   │                    │
         │                   ▼                    │
         │          ┌─────────────────┐           │
         └─────────►│ PASSWORD MODE   ├───────────┘
                    │                 │
                    │ Display:        │
                    │ • Large PIN     │
                    │ • Timer (30s)   │
                    │ • Instructions  │
                    │ • QR Code       │
                    └─────────────────┘

Transition Conditions:
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
STATUS → PASSWORD:
  • Fingerprint sensor detects valid fingerprint (ID 1-127)
  • Admin clicks "Show Password" button in web interface

PASSWORD → STATUS:
  • 30-second timer expires (automatic)
  • Admin clicks "Hide Password" button in web interface

Interrupts (from any state):
  • LoRa packet received → Update display data, stay in current mode
  • Notification received → Show notification banner, stay in current mode
  • Web admin request → Process, potentially change mode
  • Schedule change → Update next class, stay in STATUS mode
```

### Room State Determination Flowchart

```
┌─────────────────────────────────────────────────────────────────┐
│              ROOM STATE DETERMINATION ALGORITHM                 │
└─────────────────────────────────────────────────────────────────┘

                        START
                          │
                          ▼
                 ┌──────────────────┐
                 │  Get Current     │
                 │  Time from RTC   │
                 └────────┬─────────┘
                          │
                          ▼
                 ┌──────────────────┐
                 │  Check if time   │      NO
                 │  is within any   ├─────────┐
                 │  class schedule  │         │
                 └────────┬─────────┘         │
                          │ YES               │
                          ▼                   ▼
                 ┌──────────────────┐   ┌──────────────────┐
                 │  STATE:          │   │  Get Occupancy   │
                 │  IN_SESSION      │   │  Count from      │
                 │                  │   │  Desk Nodes      │
                 │  LED: Blue       │   └────────┬─────────┘
                 │  Display: Next   │            │
                 │  Class Info      │            ▼
                 └──────────────────┘   ┌──────────────────┐
                                        │  Occupancy > 0?  │
                                        └────────┬─────────┘
                                                 │
                                    ┌────────────┴────────────┐
                                    │ YES                 NO  │
                                    ▼                         ▼
                           ┌──────────────────┐     ┌──────────────────┐
                           │  STATE:          │     │  STATE:          │
                           │  OCCUPIED        │     │  AVAILABLE       │
                           │                  │     │                  │
                           │  LED: Yellow     │     │  LED: Green      │
                           │  Display:        │     │  Display:        │
                           │  X/20 Occupied   │     │  0/20 Occupied   │
                           └──────────────────┘     └──────────────────┘

Special Cases:
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
NO_SIGNAL State:
  • Triggered if no LoRa packets received for >2 minutes
  • LED: Red slow blink (1s on, 1s off)
  • Display: "⚠ Sensor Connection Lost"

Notification Override:
  • WARNING: Yellow LED (overrides OCCUPIED color)
  • ALERT: Flashing Red/Orange/White (overrides any state)
  • Display shows notification message
```

### Communication Protocol Stack

```
┌─────────────────────────────────────────────────────────────────┐
│                    COMMUNICATION PROTOCOL STACK                 │
└─────────────────────────────────────────────────────────────────┘

WEATHER STATION ──► DOOR NODE (LoRa P2P):
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Layer 7: Application    │ WeatherPacket (21 bytes)
Layer 6: Presentation   │ Struct serialization (packed)
Layer 5: Session        │ Stateless (no session)
Layer 4: Transport      │ None (no ACK, connectionless)
Layer 3: Network        │ LoRa modulation (SF9, BW125, CR7)
Layer 2: Data Link      │ RadioLib packet framing
Layer 1: Physical       │ SX1276/78 radio @ 915 MHz

DESK NODE ──► DOOR NODE (LoRa P2P):
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Layer 7: Application    │ OccupancyPacket (16 bytes)
Layer 6: Presentation   │ Struct serialization (packed)
Layer 5: Session        │ Stateless (no session)
Layer 4: Transport      │ None (no ACK, connectionless)
Layer 3: Network        │ LoRa modulation (SF9, BW125, CR7)
Layer 2: Data Link      │ RadioLib packet framing
Layer 1: Physical       │ SX1276/78 radio @ 915 MHz

DOOR NODE ──► THE THINGS NETWORK (LoRaWAN):
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Layer 7: Application    │ User-defined payload
Layer 6: Presentation   │ Binary encoding
Layer 5: Session        │ LoRaWAN session (OTAA)
Layer 4: Transport      │ Confirmed/Unconfirmed uplink
Layer 3: Network        │ LoRaWAN MAC (OTAA, ADR)
Layer 2: Data Link      │ LoRa PHY (SF7-12, adaptive)
Layer 1: Physical       │ SX1276/78 radio @ 915 MHz

WEB CLIENT ──► DOOR NODE (WiFi HTTP):
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Layer 7: Application    │ HTTP/1.1 (GET, POST)
Layer 6: Presentation   │ HTML, JSON, URL-encoded
Layer 5: Session        │ Cookie-based sessions
Layer 4: Transport      │ TCP (port 80)
Layer 3: Network        │ IP (DHCP-assigned)
Layer 2: Data Link      │ WiFi 802.11 b/g/n
Layer 1: Physical       │ 2.4 GHz radio (ESP32)

DOOR NODE ──► FIREBASE (HTTPS):
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Layer 7: Application    │ HTTPS REST API
Layer 6: Presentation   │ JSON
Layer 5: Session        │ TLS 1.2/1.3 (encrypted)
Layer 4: Transport      │ TCP (port 443)
Layer 3: Network        │ IP (internet routing)
Layer 2: Data Link      │ WiFi 802.11 b/g/n
Layer 1: Physical       │ 2.4 GHz radio (ESP32)

DOOR NODE ──► ARDUINO NANO (UART):
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
Layer 7: Application    │ Text commands (RGB:R,G,B)
Layer 6: Presentation   │ ASCII encoding
Layer 5: Session        │ Request-response (1s timeout)
Layer 4: Transport      │ None (point-to-point)
Layer 3: Network        │ None (direct connection)
Layer 2: Data Link      │ UART (9600 baud, 8N1)
Layer 1: Physical       │ Serial TTL (3.3V logic)
```

---

## Behavioral Specifications

### Weather Station Behaviors

#### Sensor Reading Behavior
```
EVERY 5 seconds:
  1. Read DHT11 (temperature, humidity)
  2. Read sound sensor (analog value)
  3. Increment sample counter
  4. Store in circular buffer (6 samples = 30s window)
  5. If buffer full:
     a. Calculate 30-second average
     b. Update display data
  6. Log to serial monitor

PIR Motion (Interrupt-driven):
  1. On RISING edge (motion detected):
     a. Increment motion event counter
     b. Update last motion timestamp
  2. Every 15 minutes:
     a. Reset motion counter (sliding window)
```

#### Comfort Score Calculation
```
EVERY 30 seconds (when buffer full):
  1. Compute Temperature Score (40% weight):
     - Optimal range: 20-23°C
     - Score = 100 if in range
     - Score = max(0, 100 - deviation*20) if outside

  2. Compute Humidity Score (30% weight):
     - Optimal range: 40-60%
     - Score = 100 if in range
     - Score = max(0, 100 - deviation*2) if outside

  3. Compute Noise Score (20% weight):
     - Optimal: <100 amplitude
     - Score = max(0, 100 - (amplitude - 100)/10)

  4. Compute Activity Score (10% weight):
     - Optimal: 2-5 events per 15 minutes
     - Score = 100 if in range
     - Score = 60 if no motion
     - Score = 80 if excessive motion (>10 events)

  5. Weighted sum:
     comfort_score = (temp*0.4 + humidity*0.3 + noise*0.2 + activity*0.1)

  6. Clamp to [0, 100]
  7. Update display
```

#### Fan Control Behavior
```
EVERY 5 seconds:
  1. Check activation conditions:
     IF temperature > FAN_ON_TEMP (24°C):
        Turn ON fan
        Log "Fan ON: High temperature"
     ELIF comfort_score < 60 AND temperature_contributing_factor:
        Turn ON fan
        Log "Fan ON: Low comfort"

  2. Check deactivation conditions:
     IF fan is ON:
        IF temperature < FAN_OFF_TEMP (22°C):
           Turn OFF fan
           Log "Fan OFF: Temperature normalized"
        ELIF room_empty_duration > 30 minutes:
           Turn OFF fan
           Log "Fan OFF: Room vacant"
```

#### Display Update Behavior
```
EVERY 60 seconds:
  1. Clear E-ink buffer
  2. Draw header bar (black background, white text)
  3. Render temperature (large font, size 3)
  4. Render humidity (large font, size 3)
  5. Render comfort score with classification:
     - Use RED text if score < 40 (Poor)
     - Use BLACK text otherwise
  6. Render motion indicator (if activity > 0)
  7. Render rating prompt: "Kindly Leave a Rating!"
  8. Draw button labels in boxes (GOOD! / BAD!)
  9. Call display.display() (blocking ~15 seconds)
  10. Log "Display updated"
```

#### LoRa Transmission Behavior
```
EVERY 30 seconds:
  1. Populate WeatherPacket struct:
     - nodeId = 1 (Weather Station)
     - packetType = PKT_TYPE_STATUS (0)
     - temperature = current average
     - humidity = current average
     - noiseLevel = current average
     - motionCount = events in last 15 minutes
     - comfortScore = calculated score
     - fanStatus = relay state (0 or 1)
     - timestamp = millis() / 1000

  2. Calculate checksum:
     checksum = XOR of all bytes in packet

  3. Transmit packet via LoRa:
     radio.transmit((uint8_t*)&packet, sizeof(packet))

  4. Log transmission status:
     "LoRa TX: Temp=23.5, Humidity=55, Comfort=85"
```

#### Button Press Behavior
```
ON Button GOOD press (GPIO 34, FALLING edge):
  1. Check debounce (200ms since last press)
  2. If valid:
     a. Play buzzer chirp (2kHz, 100ms)
     b. Store rating event (timestamp, isGood=true)
     c. Add to circular buffer (max 10 ratings)
     d. Log "User rated: GOOD"

ON Button BAD press (GPIO 39, FALLING edge):
  1. Check debounce (200ms since last press)
  2. If valid:
     a. Play buzzer chirp (2kHz, 100ms)
     b. Store rating event (timestamp, isGood=false)
     c. Add to circular buffer (max 10 ratings)
     d. Log "User rated: BAD"
```

---

### Door Node Behaviors

#### Fingerprint Authentication Behavior
```
CONTINUOUS (non-blocking):
  1. Check if finger is placed on sensor:
     status = finger.getImage()

  2. If finger detected:
     a. Convert image to template
     b. Search database (IDs 1-127)
     c. If match found:
        - Log "Fingerprint matched: ID=X, Name=John"
        - Send UART command to Nano: "BUZZ:2500,150"
        - Wait 200ms
        - Send UART command: "BUZZ:2500,150" (second beep)
        - Trigger password display mode
        - Update e-ink to show PASSWORD mode
     d. If no match:
        - Log "Fingerprint not recognized"
        - Send UART command: "BUZZ:1000,500" (long low beep)

  3. Delay 100ms (prevent rapid re-scanning)
  4. Repeat
```

#### Display Mode Switching Behavior
```
ON Fingerprint Match:
  1. Set displayMode = MODE_PASSWORD
  2. Start 30-second countdown timer
  3. Update display immediately (show large PIN)
  4. Log "Display mode: PASSWORD"

ON 30-second timer expiry:
  1. Set displayMode = MODE_STATUS
  2. Update display immediately (show room status)
  3. Log "Display mode: STATUS (timeout)"

ON Web admin toggle request:
  1. If request = "show_password":
     a. Set displayMode = MODE_PASSWORD
     b. Start 30-second countdown timer (if not admin override)
     c. Update display
  2. If request = "hide_password":
     a. Set displayMode = MODE_STATUS
     b. Stop countdown timer
     c. Update display
  3. Send HTTP response: {"success": true}
```

#### LoRa Reception Behavior
```
EVERY 5 seconds:
  1. Check for LoRa packet:
     IF radio.available():
        size = radio.getPacketLength()
        radio.readData(buffer, size)

  2. Validate packet:
     a. Check size matches expected struct
     b. Calculate checksum
     c. Compare with packet checksum
     d. If invalid: discard, log error

  3. Determine packet type:
     CASE packetType == PKT_TYPE_STATUS (0):
        a. Cast to WeatherPacket
        b. Extract temperature, humidity, comfort
        c. Update room data
        d. Trigger display refresh (if in STATUS mode)
        e. Log "Weather update: Temp=23.5, Comfort=85"

     CASE packetType == PKT_TYPE_OCCUPANCY (3):
        a. Cast to OccupancyPacket
        b. Update desk array[deskId] = occupied
        c. Recalculate total occupancy count
        d. Trigger display refresh (throttled to 30s)
        e. Log "Desk #5 occupied, total: 12/20"

     CASE packetType == PKT_TYPE_ALERT (1):
        a. Cast to NotificationPacket
        b. Validate password ("secret123")
        c. If valid:
           - Add to notification log (max 20)
           - Set LED pattern based on type (WARNING/ALERT)
           - Trigger display update (show notification)
           - Log "Notification: <message>"
        d. If invalid:
           - Discard packet
           - Log "Notification rejected: invalid password"
```

#### Schedule Management Behavior
```
AT BOOT:
  1. Connect to WiFi
  2. Attempt Firebase schedule fetch:
     a. HTTPS GET to /getSchedule endpoint
     b. Parse JSON response
     c. Populate scheduleEntries array
  3. If fetch fails:
     a. Load fallback schedule (hardcoded)
     b. Log "Using fallback schedule"

EVERY 60 seconds:
  1. Get current time from Nano (UART command: "TIME:GET")
  2. Parse response: "TIME:2025-11-28 14:30:00"
  3. Search scheduleEntries for next class:
     a. Find entry with dayOfWeek == current day
     b. Find entry with time > current time
     c. If none today, find earliest on next day
  4. Update nextClassString:
     "SOEN 422 Lab @ 2:30 PM"
  5. Determine room state (IN_SESSION/OCCUPIED/AVAILABLE)
  6. Update display (if changed)
```

#### RGB LED Control Behavior
```
EVERY 1 second:
  1. Determine desired LED pattern based on room state:

     CASE STATE_AVAILABLE:
        color = GREEN (0, 255, 0)
        mode = LED_SOLID

     CASE STATE_IN_SESSION:
        color = BLUE (0, 0, 255)
        mode = LED_SOLID

     CASE STATE_OCCUPIED:
        color = YELLOW (255, 255, 0)
        mode = LED_SOLID

     CASE STATE_NO_SIGNAL:
        color = RED (255, 0, 0)
        mode = LED_BLINK_SLOW (1s on, 1s off)

     CASE activeNotification.type == NOTIF_WARNING:
        color = YELLOW (255, 255, 0)
        mode = LED_SOLID (overrides state)

     CASE activeNotification.type == NOTIF_ALERT:
        colors = [RED, ORANGE, WHITE]
        mode = LED_FLASH_MULTI (200ms each color)

  2. Send UART command to Nano:
     "RGB:R,G,B"

  3. Handle blinking/flashing:
     IF mode == LED_BLINK_SLOW:
        IF (currentMillis / 1000) % 2 == 0:
           Send "RGB:R,G,B"
        ELSE:
           Send "RGB:0,0,0" (OFF)

     IF mode == LED_FLASH_MULTI:
        colorIndex = (currentMillis / 200) % 3
        Send "RGB:colors[colorIndex]"
```

#### Web Server Request Handling
```
ON HTTP Request:
  1. Parse request (method, path, headers, body)
  2. Check authentication (session cookie)
  3. Route to handler:

ROUTE: POST /login
  1. Parse username and password from body
  2. Check credentials:
     IF (user=="admin" AND pass=="admin") OR (user=="student" AND pass=="student"):
        a. Generate random session token (16 hex chars)
        b. Store in sessionToken variable
        c. Set cookie: "session_token=<token>"
        d. Respond: {"success": true, "role": "admin"}
     ELSE:
        Respond: {"success": false, "error": "Invalid credentials"}

ROUTE: POST /enroll
  1. Check admin authentication
  2. Parse fingerprintId and username from body
  3. Start enrollment process:
     a. Send command to R503: "Capture image 1"
     b. Wait for finger removal
     c. Send command: "Capture image 2"
     d. Send command: "Create template"
     e. Send command: "Store at ID=fingerprintId"
  4. If success:
     a. Store in fingerprintNames map: [fingerprintId] = username
     b. Respond: {"success": true}
  5. If failure:
     Respond: {"success": false, "error": "Enrollment failed at step X"}

ROUTE: POST /setPassword
  1. Check admin authentication
  2. Parse newPassword from body
  3. Validate format (6 digits, 0-9 only)
  4. Write to NVS:
     preferences.putString("door_pwd", newPassword)
  5. Update in-memory variable
  6. Respond: {"success": true}
  7. Log "Password updated to: <newPassword>"
```

---

### Desk Node Behaviors

#### Distance Measurement Behavior
```
EVERY 500ms:
  1. Prepare for measurement:
     digitalWrite(TRIG, LOW)
     delayMicroseconds(2)

  2. Send ultrasonic pulse:
     digitalWrite(TRIG, HIGH)
     delayMicroseconds(10)
     digitalWrite(TRIG, LOW)

  3. Measure echo time:
     duration = pulseIn(ECHO, HIGH, timeout=30000) // 30ms timeout

  4. Calculate distance:
     distance = (duration * 0.0343) / 2  // cm

  5. Add to sample buffer (5 samples)

  6. If buffer full:
     a. Remove outliers (>20% deviation from median)
     b. Calculate median distance
     c. Return median as final measurement
```

#### Occupancy Categorization Behavior
```
ON new distance measurement:
  1. Categorize occupancy:
     IF distance > 120:
        occupancy = 0 (EMPTY)
        ergonomicState = DIST_EMPTY
     ELSE:
        occupancy = 1 (OCCUPIED)

        IF distance < 40:
           ergonomicState = DIST_TOO_CLOSE
        ELIF distance >= 40 AND distance <= 70:
           ergonomicState = DIST_OPTIMAL
        ELSE: // distance > 70 AND distance <= 120
           ergonomicState = DIST_TOO_FAR

  2. Log state change (if changed):
     "Desk #1: OCCUPIED, Distance=55cm, Ergonomic=OPTIMAL"

  3. Update global state variables
```

#### Ergonomic Warning Behavior
```
EVERY 1 second:
  1. Check ergonomic state duration:
     IF ergonomicState == DIST_TOO_CLOSE:
        badPostureDuration += 1

        IF badPostureDuration >= 30:  // 30 seconds
           a. Play warning chirp (2kHz, 200ms)
           b. Log "Ergonomic warning: Too close for 30s"
           c. Reset counter (will warn again in 30s if still too close)
     ELSE:
        badPostureDuration = 0
```

#### LoRa Transmission Behavior
```
EVERY 10 seconds:
  1. Populate OccupancyPacket:
     packet.packetType = PKT_TYPE_OCCUPANCY (3)
     packet.deskId = DESK_ID (1-255, configured in code)
     packet.occupied = currentOccupancy (0 or 1)
     packet.distance = currentDistance (float, cm)
     packet.ergonomicState = currentErgonomicState (0-3)
     packet.timestamp = millis() / 1000

  2. Calculate checksum:
     checksum = XOR of all bytes

  3. Transmit:
     radio.transmit((uint8_t*)&packet, sizeof(packet))

  4. Log:
     "LoRa TX: Desk=#1, Occupied=1, Distance=55.3cm, Ergonomic=OPTIMAL"
```

---

### Arduino Nano Behaviors

#### UART Command Processing
```
CONTINUOUS (in loop):
  1. Check for serial data:
     IF Serial.available():
        command = Serial.readStringUntil('\n')

  2. Parse command:
     CASE command starts with "RGB:":
        a. Extract R, G, B values (0-255)
        b. Validate range
        c. Set PWM outputs:
           analogWrite(PIN_RED, R)
           analogWrite(PIN_GREEN, G)
           analogWrite(PIN_BLUE, B)
        d. Respond: "OK"

     CASE command == "TIME:GET":
        a. Read DS1307 RTC (I2C)
        b. Format: "YYYY-MM-DD HH:MM:SS"
        c. Respond: "TIME:2025-11-28 14:30:00"

     CASE command == "TIME:UNIX":
        a. Read DS1307 RTC
        b. Convert to Unix timestamp
        c. Respond: "UNIX:1732809000"

     CASE command starts with "TIME:SET,":
        a. Extract Unix timestamp
        b. Convert to DateTime struct
        c. Write to DS1307 (I2C)
        d. Respond: "OK"

     CASE command starts with "BUZZ:":
        a. Extract frequency (Hz) and duration (ms)
        b. Validate ranges:
           frequency: 20-20000 Hz
           duration: 1-10000 ms
        c. Play tone:
           tone(PIN_BUZZER, frequency, duration)
        d. Respond: "OK"

     CASE command == "BUZZ:OFF":
        a. Stop buzzer:
           noTone(PIN_BUZZER)
        b. Respond: "OK"

     CASE command == "PING":
        Respond: "PONG"

     DEFAULT:
        Respond: "ERROR:Unknown command"

  3. Timeout handling:
     IF no command received for 1 second:
        Continue (non-blocking, no timeout action)
```

#### RTC Timekeeping Behavior
```
AT BOOT:
  1. Initialize I2C (Wire.begin())
  2. Check if RTC is running:
     IF RTC.isrunning() == false:
        a. Set default time (compile time or epoch)
        b. Log warning to serial
  3. Optionally set time from compile time:
     RTC.adjust(DateTime(F(__DATE__), F(__TIME__)))

DURING OPERATION:
  - RTC runs independently on DS1307 chip
  - Battery backup maintains time during power loss
  - TTGO queries time via UART commands as needed
  - No continuous polling (reduces I2C traffic)
```

---

## Communication Protocols

### LoRa P2P Protocol

#### Physical Layer Specifications
- **Radio IC:** SX1276/SX1278 (built-in to TTGO LoRa32)
- **Frequency:** 915 MHz (US), configurable for 868 MHz (EU), 433 MHz (Asia)
- **Modulation:** LoRa (Chirp Spread Spectrum)
- **Spreading Factor:** 9 (512 chips/symbol)
- **Bandwidth:** 125 kHz
- **Coding Rate:** 4/7 (forward error correction)
- **Sync Word:** 0x12 (private network)
- **Preamble Length:** 8 symbols
- **TX Power:** 17 dBm (Weather), 14 dBm (Desk)
- **Range:** ~1 km line-of-sight, ~200m indoor

#### Link Budget
```
TX Power: +17 dBm
RX Sensitivity: -136 dBm (SF9, BW125)
Link Budget: 153 dB
Path Loss (Free Space, 1km): ~100 dB
Margin: ~53 dB (excellent)
```

#### Packet Structure (Binary)
```
┌─────────────────────────────────────────────────────────┐
│  RadioLib Frame (automatically added by library)        │
├─────────────────────────────────────────────────────────┤
│  Preamble (8 symbols)                                   │
│  Sync Word (0x12)                                       │
│  Header (explicit mode, includes length and CRC)        │
├─────────────────────────────────────────────────────────┤
│  PAYLOAD (application data, variable length)            │
│  ┌─────────────────────────────────────────────────┐   │
│  │  WeatherPacket (21 bytes) OR                    │   │
│  │  OccupancyPacket (16 bytes) OR                  │   │
│  │  NotificationPacket (87 bytes)                  │   │
│  └─────────────────────────────────────────────────┘   │
├─────────────────────────────────────────────────────────┤
│  CRC (automatically added by SX1276)                    │
└─────────────────────────────────────────────────────────┘

Total air time (SF9, BW125, 21-byte payload): ~330ms
```

#### Error Handling
- **Checksum Validation:** XOR checksum in each packet
- **CRC Check:** Hardware CRC on SX1276 (catches bit errors)
- **Timeout:** 5-second receive timeout (Door Node polling)
- **Retry Policy:** No retries (best-effort delivery)
- **Packet Loss:** Acceptable (next update in 10-30 seconds)

#### Throughput Analysis
```
Weather Station: 21 bytes / 30s = 0.7 bytes/s = 5.6 bps
Desk Node (single): 16 bytes / 10s = 1.6 bytes/s = 12.8 bps
Desk Node (20 nodes): 20 * 1.6 = 32 bytes/s = 256 bps
Total network throughput: ~270 bps

LoRa capacity (SF9, BW125): ~980 bps
Utilization: ~28% (safe margin)
```

---

### LoRaWAN Protocol (Optional)

#### Network Architecture
```
DOOR NODE ──► TTN Gateway ──► TTN Network Server ──► Application Server
  (TTGO)        (LoRaWAN)        (Cloud)              (Firebase/Custom)
```

#### Activation Method: OTAA (Over-The-Air Activation)

**Device Configuration:**
- **DevEUI:** 70B3D57ED007459D (unique device identifier)
- **AppEUI:** (configured in TTN console)
- **AppKey:** (configured in TTN console, secret)

**Join Procedure:**
1. Device sends Join Request (contains DevEUI, AppEUI, DevNonce)
2. Network Server validates request
3. Network Server sends Join Accept (encrypted with AppKey)
4. Device derives session keys:
   - NwkSKey (network session key)
   - AppSKey (application session key)
5. Device is now joined, can send uplinks

**Uplink Transmission:**
```cpp
// Example: Send authentication request
uint8_t payload[] = {fingerprintId, matched};
lorawan.sendUplink(payload, sizeof(payload), port=1, confirmed=true);
```

**Data Rate:** Adaptive (ADR enabled)
- Starts at SF12 (slowest, longest range)
- Network optimizes to higher data rates (SF7-SF9)

**Duty Cycle:** 1% (European regulations)
- Max transmit time: 36 seconds per hour

---

### WiFi HTTP Protocol (Door Node Web Server)

#### Network Configuration
```
Mode: Station (STA)
SSID: "phone"
Password: "carci707"
IP Assignment: DHCP
Server Port: 80 (HTTP, not HTTPS in prototype)
```

#### Session Management
```
Cookie Name: session_token
Cookie Value: 16-character hex string (randomized)
Cookie Path: /
Cookie Expiry: Session (cleared on browser close)

Validation:
  IF request.cookie("session_token") == serverSessionToken:
     User is authenticated
  ELSE:
     Redirect to /login
```

#### API Endpoints

**Authentication:**
```
POST /login
Request Body: username=admin&password=admin (URL-encoded)
Response: {"success": true, "role": "admin"}
Cookie: session_token=<random_hex>
```

**Toggle Password Display:**
```
POST /toggle
Request Body: (empty)
Response: {"success": true, "passwordVisible": true}
Effect: Switches display mode to PASSWORD (or back to STATUS)
```

**Enroll Fingerprint:**
```
POST /enroll
Request Body: {"fingerprintId": 5, "username": "Alice"}
Response: {"success": true}
Process:
  1. Guides user through two-finger scan
  2. Creates template
  3. Stores at fingerprintId
  4. Maps ID to username
```

**List Fingerprints:**
```
GET /list
Response: [
  {"id": 1, "name": "John"},
  {"id": 2, "name": "Jane"},
  {"id": 5, "name": "Alice"}
]
```

**Delete Fingerprint:**
```
POST /delete
Request Body: {"fingerprintId": 5}
Response: {"success": true}
Effect: Removes template from R503 sensor, removes from map
```

**Get/Set Password:**
```
GET /getPassword
Response: {"password": "123456"}

POST /setPassword
Request Body: {"password": "654321"}
Response: {"success": true}
Effect: Updates NVS storage, updates in-memory password
```

---

### UART Protocol (TTGO ↔ Arduino Nano)

#### Physical Connection
```
TTGO GPIO 22 (TX) ──► Nano D0 (RX)
TTGO GPIO 21 (RX) ◄── Nano D1 (TX)
GND ───────────────── GND
```

#### Serial Configuration
- **Baud Rate:** 9600
- **Data Bits:** 8
- **Parity:** None
- **Stop Bits:** 1
- **Flow Control:** None (no RTS/CTS)

#### Command Format
```
<COMMAND>:<PARAM1>,<PARAM2>,...\n

Examples:
  RGB:255,0,0\n          // Set LED to red
  BUZZ:2000,500\n        // 2kHz tone for 500ms
  TIME:GET\n             // Request current time
  TIME:SET,1732809000\n  // Set time to Unix timestamp
```

#### Response Format
```
OK\n                 // Success, no data
OK:<data>\n          // Success with data
ERROR:<message>\n    // Failure with reason

Examples:
  OK\n
  TIME:2025-11-28 14:30:00\n
  UNIX:1732809000\n
  ERROR:Invalid RGB value\n
```

#### Timeout and Error Handling
```
TTGO (sender) side:
  1. Send command with \n terminator
  2. Wait up to 1000ms for response
  3. If timeout:
     a. Log "UART timeout: <command>"
     b. Optionally retry (max 3 attempts)
  4. If response starts with "ERROR:":
     a. Log error message
     b. Handle gracefully (don't crash)

Nano (receiver) side:
  1. Read command until \n
  2. Process command
  3. Send response within 100ms
  4. If command invalid, send "ERROR:<reason>"
```

---

## Software Architecture

### Modular Design - Door Node

The Door Node was refactored from a 1,400-line monolithic file into 14 specialized modules, demonstrating advanced software engineering principles.

#### Module Dependency Graph
```
┌─────────────────────────────────────────────────────────────────┐
│                     DoorNode_New.cpp (Orchestrator)             │
│                            280 lines                             │
└─────────┬───────────────────────────────────────────────────────┘
          │
          ├─► Auth/FingerprintAuth (268 lines)
          │   └─► Hardware/HardwareManager (buzzer control)
          │
          ├─► Display/DisplayRenderer (72 lines)
          │   ├─► Display/PasswordDisplay (64 lines)
          │   │   └─► Utils/DisplayUtils (61 lines)
          │   ├─► Display/StatusDisplay (154 lines)
          │   │   └─► Utils/DisplayUtils
          │   └─► Display/QRCodeGenerator (60 lines)
          │
          ├─► Hardware/HardwareManager (77 lines)
          │   └─► Interrupts (button, door sensor)
          │
          ├─► Web/WebServerManager (167 lines)
          │   ├─► Web/AuthMiddleware (56 lines)
          │   ├─► Web/WebPageRenderer (HTML generation)
          │   └─► Auth/FingerprintAuth
          │
          ├─► Schedule/ScheduleManager (148 lines)
          │   ├─► Firebase API (schedule fetch)
          │   └─► Fallback schedule (hardcoded)
          │
          ├─► Schedule/StateManager (107 lines)
          │   ├─► Schedule/ScheduleManager (class detection)
          │   └─► NanoController (LED control)
          │
          ├─► Notifications/NotificationManager
          │   └─► Storage for 20 notification logs
          │
          ├─► Security/PasswordManager
          │   └─► NVS storage (Preferences library)
          │
          ├─► Core/LoRaComm (37 lines)
          │   ├─► RadioLib (LoRa/LoRaWAN)
          │   └─► PacketValidator (checksum)
          │
          └─► Utils/ComfortCalculator (59 lines)
              └─► Weather data → Comfort score

Common Dependencies:
  • CommonTypes.h (shared data structures)
  • NanoController.h (UART interface to Nano)
  • Arduino.h (core framework)
```

#### Design Patterns Used

**1. Singleton Pattern**
```cpp
// HardwareManager (single instance managing GPIO)
class HardwareManager {
private:
    static HardwareManager* instance;
    HardwareManager() {}  // Private constructor
public:
    static HardwareManager* getInstance();
};
```

**2. Observer Pattern (Callback-based)**
```cpp
// FingerprintAuth notifies DoorNode on successful auth
typedef void (*AuthCallback)(uint8_t fingerprintId);

class FingerprintAuth {
private:
    AuthCallback authCallback;
public:
    void setAuthCallback(AuthCallback callback) {
        authCallback = callback;
    }

    void checkFingerprint() {
        if (match_found) {
            if (authCallback != nullptr) {
                authCallback(matchedId);  // Notify orchestrator
            }
        }
    }
};

// Usage in DoorNode
void onAuthSuccess(uint8_t id) {
    // Handle authentication (show password, log, etc.)
}
fingerAuth.setAuthCallback(onAuthSuccess);
```

**3. Facade Pattern**
```cpp
// DisplayRenderer provides simple interface to complex display subsystem
class DisplayRenderer {
public:
    void showStatus(RoomData data);     // Hides complexity of StatusDisplay
    void showPassword(const char* pin);  // Hides complexity of PasswordDisplay
};

// Instead of:
statusDisplay.clear();
statusDisplay.drawHeader();
statusDisplay.drawOccupancy();
statusDisplay.drawComfort();
// ... 15 more calls

// Just:
displayRenderer.showStatus(roomData);
```

**4. Strategy Pattern**
```cpp
// Different display modes use different rendering strategies
enum DisplayMode { MODE_STATUS, MODE_PASSWORD };

class DisplayRenderer {
private:
    DisplayMode currentMode;
public:
    void render() {
        if (currentMode == MODE_STATUS) {
            statusDisplay.render();    // Strategy 1
        } else {
            passwordDisplay.render();  // Strategy 2
        }
    }
};
```

---

### Weather Station Architecture

#### Class Structure
```
WeatherStation (include/WeatherStation.h, src/WeatherStation.cpp)
  ├─ Private Members:
  │  ├─ Adafruit_SSD1680* display
  │  ├─ DHT* dht
  │  ├─ SX1276* radio (LoRa)
  │  ├─ float tempSamples[6], humiditySamples[6]
  │  ├─ uint16_t noiseSamples[6]
  │  ├─ uint8_t comfortScore
  │  ├─ bool fanActive
  │  └─ RatingEvent ratings[10]
  │
  ├─ Public Methods:
  │  ├─ void begin()              // Initialize hardware
  │  ├─ void update()             // Main loop (non-blocking)
  │  ├─ uint8_t getComfortScore() // Getter for comfort score
  │  └─ float getTemperature()    // Getter for temperature
  │
  └─ Private Methods:
     ├─ void readSensors()
     ├─ void calculateComfortScore()
     ├─ void updateDisplay()
     ├─ void updateFanControl()
     ├─ void sendLoRaPacket()
     ├─ void checkButtons()
     └─ void handleRating(bool isGood)
```

#### Non-Blocking Timing
```cpp
// Instead of delay(), use millis() timing
unsigned long lastSensorRead = 0;
unsigned long lastDisplayUpdate = 0;
unsigned long lastLoRaTransmit = 0;

void WeatherStation::update() {
    unsigned long now = millis();

    // Sensor reading (every 5s)
    if (now - lastSensorRead >= 5000) {
        readSensors();
        lastSensorRead = now;
    }

    // Display update (every 60s)
    if (now - lastDisplayUpdate >= 60000) {
        updateDisplay();  // Blocks for ~15s, acceptable trade-off
        lastDisplayUpdate = now;
    }

    // LoRa transmission (every 30s)
    if (now - lastLoRaTransmit >= 30000) {
        sendLoRaPacket();
        lastLoRaTransmit = now;
    }

    // Non-blocking checks
    checkButtons();
    updateFanControl();
}
```

---

### Desk Node Architecture

#### Simplified Single-File Design
```
DeskNode (include/DeskNode.h, src/DeskNode.cpp)
  ├─ Private Members:
  │  ├─ SX1276* radio
  │  ├─ float distanceSamples[5]
  │  ├─ uint8_t occupancy
  │  ├─ uint8_t ergonomicState
  │  └─ unsigned long badPostureDuration
  │
  ├─ Public Methods:
  │  ├─ void begin()
  │  └─ void update()
  │
  └─ Private Methods:
     ├─ float readUltrasonic()
     ├─ void categorizeOccupancy()
     ├─ void checkErgonomics()
     └─ void sendLoRaPacket()
```

**Rationale for simplicity:**
- Single-purpose device (only occupancy detection)
- No user interface (just sensor + radio)
- Minimal state management
- No need for modularity (total code: ~250 lines)

---

## Configuration and Setup

### Development Environment Setup

#### Prerequisites
```bash
# Install PlatformIO
pip install platformio

# Or use VS Code extension:
# 1. Open VS Code
# 2. Extensions → Search "PlatformIO IDE"
# 3. Install
```

#### Clone and Build
```bash
cd /path/to/projects
git clone <repository_url> SOEN422_FinalProject
cd SOEN422_FinalProject

# Build specific environment
pio run -e weather-station
pio run -e door-node
pio run -e desk-node
pio run -e nano

# Upload to device
pio run -e weather-station --target upload

# Open serial monitor
pio device monitor -e weather-station
```

---

### Hardware Setup

#### Weather Station Wiring
See [WIRING_GUIDE.md](WIRING_GUIDE.md) for detailed connections.

**Critical Steps:**
1. Connect external pullup resistors (10kΩ for buttons, 4.7kΩ for DHT11)
2. Attach LoRa antenna before powering on (prevents damage)
3. Use 5V 2A power supply (not USB from computer)
4. Connect relay with isolated circuit (fan powered separately)

#### Door Node Wiring
See [DOOR_NODE_WIRING_GUIDE.md](DOOR_NODE_WIRING_GUIDE.md) for detailed connections.

**Critical Steps:**
1. Connect Arduino Nano via UART (TX→RX, RX→TX)
2. Wire R503 fingerprint sensor to correct UART2 pins (GPIO 0, 39)
3. Connect DS1307 RTC battery (CR2032) for time persistence
4. Test QR code readability (use phone camera)

#### Desk Node Wiring
**HC-SR04 Connections:**
```
HC-SR04 VCC  → TTGO 5V (VIN)
HC-SR04 TRIG → TTGO GPIO 25
HC-SR04 ECHO → TTGO GPIO 36 (input-only pin!)
HC-SR04 GND  → TTGO GND
```

**Antenna:**
- Attach external LoRa antenna (SMA connector)

---

### Software Configuration

#### WiFi Credentials (Door Node)
Edit [src/DoorNode/Web/WebServerManager.cpp](src/DoorNode/Web/WebServerManager.cpp):
```cpp
#define WIFI_STATION_SSID "your_wifi_name"
#define WIFI_STATION_PASSWORD "your_wifi_password"
```

#### Firebase Configuration (Door Node)
Edit [src/DoorNode/Schedule/ScheduleManager.cpp](src/DoorNode/Schedule/ScheduleManager.cpp):
```cpp
const char* firebaseUrl = "https://us-central1-your-project-id.cloudfunctions.net";
const char* apiKey = "your_api_key";
```

#### LoRa Frequency (All Nodes)
Edit frequency based on region:
```cpp
// USA
#define LORA_FREQUENCY 915.0

// Europe
#define LORA_FREQUENCY 868.0

// Asia
#define LORA_FREQUENCY 433.0
```

#### Desk ID (Desk Node)
Edit [include/DeskNode.h](include/DeskNode.h):
```cpp
#define DESK_ID 1  // Unique per desk (1-20)
```

---

## Data Structures

### WeatherPacket
```cpp
struct WeatherPacket {
    uint8_t nodeId;        // 1=Weather Station
    uint8_t packetType;    // 0=STATUS, 1=ALERT, 2=RATING
    float temperature;     // Celsius
    float humidity;        // Percentage
    uint16_t noiseLevel;   // ADC amplitude (0-4095)
    uint8_t motionCount;   // Events in 15-min window
    uint8_t comfortScore;  // 0-100
    uint8_t fanStatus;     // 0=OFF, 1=ON
    uint32_t timestamp;    // Unix timestamp (seconds since epoch)
    uint8_t checksum;      // XOR of all bytes
} __attribute__((packed));

// Size: 21 bytes
```

### OccupancyPacket
```cpp
struct OccupancyPacket {
    uint8_t packetType;      // 3=OCCUPANCY
    uint8_t deskId;          // 1-255
    uint8_t occupied;        // 0=empty, 1=occupied
    float distance;          // Current distance (cm)
    uint8_t ergonomicState;  // 0=empty, 1=too_close, 2=optimal, 3=too_far
    uint32_t timestamp;      // Unix timestamp
    uint8_t checksum;        // XOR checksum
} __attribute__((packed));

// Size: 16 bytes
```

### NotificationPacket
```cpp
struct NotificationPacket {
    uint8_t packetType;         // 1=ALERT
    uint8_t notificationType;   // 0=WARNING, 1=ALERT
    char password[16];          // "secret123" (authentication)
    char message[64];           // Notification text
    uint32_t timestamp;         // Unix timestamp
    uint8_t checksum;           // XOR checksum
} __attribute__((packed));

// Size: 87 bytes
```

### ScheduleEntry
```cpp
struct ScheduleEntry {
    uint8_t dayOfWeek;     // 1=Monday, 7=Sunday
    uint8_t hour;          // 0-23
    uint8_t minute;        // 0-59
    uint8_t duration;      // Minutes
    char courseName[32];   // e.g., "SOEN 422 Lab"
    char instructor[32];   // e.g., "Dr. Smith"
};

// Size: 68 bytes
```

### RoomData (Display Rendering)
```cpp
struct RoomData {
    const char* roomId;              // "H967"
    int currentOccupancy;            // 0-20
    int maxOccupancy;                // 20
    int comfortScore;                // 0-100
    const char* comfortLevel;        // "Excellent"/"Good"/"Fair"/"Poor"
    float temperature;               // 23.5
    float humidity;                  // 55.0
    const char* nextClass;           // "SOEN 422 Lab @ 2:30 PM"
    bool doorOpen;                   // true/false
    unsigned long dataAge;           // Seconds since last update
    bool wifiConnected;              // true/false
    bool passwordVisible;            // true/false
    String webServerURL;             // "http://192.168.1.123"
    const char* notificationMessage; // "⚠ WARNING: Guest at front door"
};

// Size: varies (due to pointers and String)
```

---

## Build Environments

### platformio.ini Configuration

**Default Environment:** `door-node`

**Available Environments:**
1. `weather-station` - Weather Station (TTGO LoRa32)
2. `door-node` - Door Node (TTGO LoRa32)
3. `desk-node` - Desk Node (TTGO LoRa32)
4. `nano` - Arduino Nano firmware (ATmega328P)
5. `guest-simulator` - Notification simulator (TTGO LoRa32)
6. `lora-test-sender` - LoRa transmitter test
7. `lora-test-receiver` - LoRa receiver test
8. `ttn-test` - The Things Network LoRaWAN test
9. `test-rgb-led` - RGB LED test (TTGO)
10. `test-rgb-diagnostic` - RGB LED pin diagnostic
11. `test-two-leds` - Simple 2-LED test

### Selective Compilation

Each environment uses `build_src_filter` to compile only necessary files:

```ini
[env:weather-station]
build_src_filter =
    -<*>                         # Exclude all
    +<WeatherStation.cpp>        # Include only WeatherStation
    +<main_weather_station.cpp>  # Include entry point

[env:door-node]
build_src_filter =
    -<*>                         # Exclude all
    +<DoorNode_New.cpp>          # Include orchestrator
    +<DoorNode/**/*.cpp>         # Include all modules
    +<main_door_node.cpp>        # Include entry point
```

**Benefits:**
- Faster compilation (only builds necessary code)
- Smaller binary size (fits in flash)
- Prevents linker errors (no duplicate `setup()` and `loop()`)

---

## Testing and Validation

### Unit Tests (test/ directory)

23 individual component tests for isolated hardware validation:

| Test | Hardware | Purpose |
|------|----------|---------|
| test_button.cpp | Tactile switch | Button press detection and debouncing |
| test_buzzer.cpp | Passive buzzer | Tone generation and frequencies |
| test_dht22.cpp | DHT11/DHT22 | Temperature and humidity reading |
| test_door_sensor.cpp | Reed switch | Door open/close detection |
| test_eink_display.cpp | E-ink 2.7" | Display rendering and refresh |
| test_fingerprint.cpp | R503 | Fingerprint enrollment and matching |
| test_lora.cpp | SX1276/78 | LoRa transmission and reception |
| test_pir.cpp | HC-SR501 | Motion detection and sensitivity |
| test_relay.cpp | Relay module | Fan control switching |
| test_rgb_led.cpp | RGB LED | Color mixing and PWM control |
| test_rtc.cpp | DS1307 | Time keeping and I2C communication |
| test_sound_sensor.cpp | KY-038 | Noise level ADC reading |
| test_ultrasonic.cpp | HC-SR04 | Distance measurement accuracy |
| ... | ... | ... |

### Integration Tests

**Weather Station System Test:**
```
1. Power on Weather Station
2. Verify serial initialization output
3. Wait for 5-second fan test (should activate)
4. Observe sensor readings every 5 seconds
5. Wait 60 seconds for first display update
6. Press GOOD button → verify buzzer chirp
7. Wave hand in front of PIR → verify motion count
8. Clap near sound sensor → verify noise spike
9. Check LoRa transmission in serial log (every 30s)
10. Verify display updates with current data
```

**Door Node System Test:**
```
1. Power on Door Node and Arduino Nano
2. Verify WiFi connection in serial monitor
3. Note IP address (e.g., 192.168.1.123)
4. Scan QR code on e-ink display with phone
5. Open web browser to IP address
6. Log in as admin (admin/admin)
7. Enroll a fingerprint (follow web prompts)
8. Test fingerprint authentication (place finger on sensor)
9. Verify display switches to PASSWORD mode
10. Wait 30 seconds → verify auto-return to STATUS mode
11. Send LoRa packet from Weather Station
12. Verify Door Node receives and displays data
13. Check RGB LED color matches room state
```

---

## Conclusion

This Smart Room Monitoring System demonstrates a production-ready IoT platform with:

- **Modularity:** 14 specialized modules (vs. 1,400-line monolith)
- **Scalability:** Supports 20 desk nodes with minimal network congestion
- **Reliability:** Non-blocking architecture, error handling, fallback mechanisms
- **Security:** Biometric authentication, password-protected notifications
- **Usability:** Web-based admin panel, QR code access, visual/audio feedback
- **Efficiency:** Hardware offloading (Nano), optimized LoRa duty cycle
- **Maintainability:** Clean separation of concerns, well-documented code

**Future Enhancements:**
- HTTPS encryption for web server
- OTA (Over-The-Air) firmware updates
- Cloud database integration (realtime occupancy analytics)
- Mobile app for remote monitoring
- Voice assistant integration (Alexa/Google Home)
- Machine learning for occupancy prediction

---

**Document Version:** 1.0
**Last Updated:** November 28, 2025
**Total Word Count:** ~11,500 words
**Total Characters:** ~95,000 characters
