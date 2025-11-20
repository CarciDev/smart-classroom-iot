# Door Node Requirements Document

## System Overview

The Door Node is a TTGO LoRa32-based authentication and room status display system featuring:
- **Web-based admin control** via WiFi with QR code access
- **R503 Fingerprint Sensor** for biometric authentication
- **2.7" Tri-color E-Ink Display** showing room status or access PIN
- **RGB LED** for visual status indication
- **RTC with class schedule** display
- **No physical buttons** - all control via web interface

---

## Core Features

### 1. Web Server & Admin Panel

**WiFi Access Point Mode:**
- SSID: `DoorNode_H967`
- Password: `admin123`
- IP Address: `192.168.4.1` (default AP mode)

**Admin Login:**
- Username: `admin`
- Password: `admin`
- Session-based authentication

**Web Interface Functions:**
- **Toggle Password Display**: Show/hide room PIN on e-ink display
- **Enroll Fingerprint**: Register new fingerprint with ID (1-127)
- **Delete Fingerprint**: Remove fingerprint by ID
- **List Fingerprints**: View all enrolled fingerprint IDs
- **View Status**: Current room occupancy, comfort score, next class

**QR Code on Display:**
- Displayed in STATUS mode bottom-right corner
- Contains: `http://192.168.4.1`
- User scans QR code → connects to WiFi → accesses admin panel

---

### 2. R503 Fingerprint Sensor

**Hardware:**
- Model: Rugged Panel Mount Fingerprint Sensor with Bi-Color LED Ring - R503
- Interface: UART (Serial)
- Capacity: 127 fingerprints max
- LED Ring: Red/Blue for feedback

**Pinout:**
- TX (Sensor Pin 3) → GPIO 39 (FINGERPRINT_RX) - Input-only pin
- RX (Sensor Pin 4) ← GPIO 0 (FINGERPRINT_TX) ⚠️ **BOOT pin - do not hold LOW during power-on**
- VCC (Pin 1) → 3.3V
- 3.3VT (Pin 6) → 3.3V (touch sensor power)
- GND (Pin 2) → GND

**Authentication Workflow:**
1. User places finger on sensor
2. R503 scans and compares to stored templates
3. **Match found:**
   - Buzzer plays success tone (2000Hz → 2500Hz chirp)
   - LED ring turns BLUE
   - Display shows "ACCESS GRANTED" briefly
4. **No match:**
   - Buzzer plays error tone (500Hz → 400Hz buzz)
   - LED ring turns RED
   - Display shows "ACCESS DENIED"

**Admin Fingerprint Enrollment:**
1. Admin logs into web panel
2. Click "Enroll New Fingerprint"
3. Enter ID number (1-127)
4. Place finger twice when prompted
5. System stores template
6. Confirmation message displayed

---

### 3. E-Ink Display Modes

#### **MODE 1: STATUS (Default)**
Display shows:
```
┌─────────────────────────────────────────┐
│ Room H967              12:45 PM Mon     │ ← Header (RED)
├─────────────────────────────────────────┤
│                                         │
│  OCCUPANCY: 5/20       [2x2 Grid]      │ ← Occupancy grid
│                                         │
│  COMFORT SCORE: 85                      │
│  Temperature: 22.5°C   Excellent        │ ← Comfort info (BLACK)
│                                         │
│  NEXT CLASS:                            │
│  09:00 AM - SOEN 422 Lab                │ ← Schedule (BLACK)
│  Dr. Smith                              │
│                                         │
├─────────────────────────────────────────┤
│ Scan for Admin Access  [QR Code]       │ ← Footer with QR (BLACK)
└─────────────────────────────────────────┘
```

#### **MODE 2: PASSWORD (Admin-Toggled)**
Display shows:
```
┌─────────────────────────────────────────┐
│ Room H967              12:45 PM Mon     │ ← Header (RED)
├─────────────────────────────────────────┤
│                                         │
│                                         │
│            ROOM ACCESS PIN              │
│                                         │
│              123456                     │ ← Large PIN (BLACK)
│                                         │
│                                         │
│     Use fingerprint sensor or           │
│     enter PIN to access room            │ ← Instructions (BLACK)
│                                         │
├─────────────────────────────────────────┤
│ Scan for Admin Access  [QR Code]       │ ← Footer with QR (BLACK)
└─────────────────────────────────────────┘
```

**Display Update:** Every 45 seconds (configurable)

---

### 4. RGB LED Status Indicator (On Arduino Nano)

**Architecture:** RGB LED is connected to **Arduino Nano** (not TTGO directly) to save GPIO pins.

**Control:** TTGO sends UART commands to Nano:  
`RGB:red,green,blue\n` (e.g., `RGB:255,0,0\n` for red)

**Arduino Nano Pin Connections:**
- Red: D9 (PWM)
- Green: D10 (PWM)
- Blue: D11 (PWM)
- Common Cathode: GND
- Each channel: 220Ω resistor

**TTGO ⟷ Nano Communication:**
- GPIO 21 (RX) ← Nano D1 (TX)
- GPIO 22 (TX) → Nano D0 (RX)
- See NANO_SETUP.md for complete Nano wiring

**Status Colors:**

| Room State | RGB Color | PWM (R,G,B) | Pattern | Meaning |
|------------|-----------|-------------|---------|---------|
| **Available** | Green | (0, 255, 0) | Solid ON | Room vacant, comfortable |
| **In Session** | Blue | (0, 0, 255) | Solid ON | Class in progress |
| **Warning** | Yellow/Orange | (255, 128, 0) | Slow blink (1s) | Uncomfortable conditions |
| **Alert** | Red | (255, 0, 0) | Fast blink (250ms) | Critical alert |
| **No Signal** | Off | (0, 0, 0) | OFF | No data from Weather Station |
| **Auth Success** | Cyan | (0, 255, 255) | 3-second pulse | Fingerprint matched |
| **Auth Fail** | Magenta | (255, 0, 128) | 3-second pulse | Fingerprint rejected |

---

### 5. RTC & Class Schedule (On Arduino Nano)

**Architecture:** DS1307 RTC is connected to **Arduino Nano** (not TTGO directly) to save GPIO pins.

**RTC Module:** DS1307 with CR2032 backup battery  
**Location:** Connected to Arduino Nano's I2C (A4/A5)

**TTGO ⟷ Nano Communication:**
- GPIO 21 (UART1 RX) ← Nano D1 (TX)
- GPIO 22 (UART1 TX) → Nano D0 (RX)
- Baud Rate: 9600
- Commands: `TIME:GET\n`, `TIME:SET,timestamp\n`

**Arduino Nano I2C Pins:**
- SDA: A4 (to RTC)
- SCL: A5 (to RTC)
- VCC: 5V (to RTC)
- GND: GND (to RTC)

**Schedule Data Format** (`data/schedule.json`):
```json
{
  "room": "H967",
  "schedule": [
    {
      "dayOfWeek": 1,
      "hour": 9,
      "minute": 0,
      "duration": 75,
      "courseName": "SOEN 422 Lab",
      "instructor": "Dr. Smith"
    },
    {
      "dayOfWeek": 3,
      "hour": 14,
      "minute": 45,
      "duration": 90,
      "courseName": "COMP 445",
      "instructor": "Prof. Johnson"
    }
  ]
}
```

**Display Logic:**
- Shows "NEXT CLASS" with time and course name
- If class is ongoing, shows "IN SESSION" instead
- If no more classes today, shows "No more classes today"

---

### 6. Web Server Routes

| Route | Method | Auth Required | Description |
|-------|--------|---------------|-------------|
| `/` | GET | No | Main page (redirects to /login if not authenticated) |
| `/login` | GET/POST | No | Login page for admin |
| `/dashboard` | GET | Yes | Admin dashboard with controls |
| `/toggle-password` | POST | Yes | Toggle password display mode |
| `/enroll-fingerprint` | POST | Yes | Start fingerprint enrollment |
| `/delete-fingerprint` | POST | Yes | Delete fingerprint by ID |
| `/list-fingerprints` | GET | Yes | List all enrolled IDs |
| `/status` | GET | Yes | JSON status of room (for AJAX updates) |
| `/logout` | GET | Yes | End admin session |

**Authentication:**
- Uses HTTP Basic Auth or session cookies
- Session timeout: 30 minutes
- Password stored in code (configurable)

---

### 7. Audio Feedback (Buzzer)

**Pin:** GPIO 2 (through 100Ω resistor)

**Tones:**
- **Success:** 2000Hz → 2500Hz chirp (300ms)
- **Error:** 500Hz → 400Hz buzz (400ms)
- **Button Click:** 1500Hz beep (100ms) - used for web interactions
- **Startup:** 1000Hz beep (200ms)

---

## Hardware Summary

| Component | Quantity | GPIO Pins | Notes |
|-----------|----------|-----------|-------|
| TTGO LoRa32 V1 | 1 | - | ESP32 main board |
| 2.7" E-Ink Display | 1 | 4,12,13,14,15,35 | Software SPI |
| R503 Fingerprint Sensor | 1 | 0 (TX), 23 (RX) | UART2 |
| DS1307 RTC Module | 1 | 19 (SCL), 21 (SDA) | I2C with CR2032 battery |
| RGB LED (Common Cathode) | 1 | 22,25,26 | With 220Ω resistors |
| Passive Buzzer | 1 | 2 | With 100Ω resistor |

**No physical buttons or door sensors required!**

---

## Pin Assignment Table

| GPIO | Function | Type | Component | Notes |
|------|----------|------|-----------|-------|
| **0** | UART TX2 | Output | R503 Fingerprint (RX) | ⚠️ BOOT pin - careful! |
| **2** | Buzzer | Output (PWM) | Passive Buzzer | 100Ω resistor |
| **4** | EPD_SCK | Output | E-Ink Display | Software SPI Clock |
| **12** | EPD_RESET | Output | E-Ink Display | Display Reset |
| **13** | EPD_MOSI | Output | E-Ink Display | Software SPI Data |
| **14** | EPD_DC | Output | E-Ink Display | Data/Command Select |
| **15** | EPD_CS | Output | E-Ink Display | Chip Select |
| **19** | I2C SCL | I/O (I2C) | RTC DS1307 | I2C Clock |
| **21** | I2C SDA | I/O (I2C) | RTC DS1307 | I2C Data |
| **22** | RGB LED - Blue | Output (PWM) | RGB LED | 220Ω resistor |
| **23** | UART RX2 | Input | R503 Fingerprint (TX) | UART receive |
| **25** | RGB LED - Green | Output (PWM) | RGB LED | 220Ω resistor |
| **26** | RGB LED - Red | Output (PWM) | RGB LED | 220Ω resistor |
| **35** | EPD_BUSY | Input-Only | E-Ink Display | Monitors display ready |

---

## Software Architecture

### Main Loop Flow

```cpp
void loop() {
  doorNode.update();  // Non-blocking update
  webServer->handleClient();  // Process web requests
  
  // Check for fingerprint scan
  int fingerId = doorNode.authenticateFingerprint();
  if (fingerId >= 0) {
    // Valid fingerprint - grant access
    doorNode.playAuthSound(true);
    doorNode.setRGBColor(0, 255, 255);  // Cyan
    // Log access event
  }
}
```

### Update Cycle

1. **Check display timer** (45 seconds) → update e-ink if needed
2. **Check RTC** → get current time for schedule
3. **Check LoRa** (if enabled) → receive weather data
4. **Update RGB LED** → based on room state
5. **Handle web server** → process HTTP requests

---

## Future Enhancements

1. **LoRa Integration:** Receive real-time data from Weather Station
2. **MQTT/Cloud:** Upload access logs to cloud database
3. **NFC/RFID:** Add card reader for additional auth method
4. **Battery Power:** Add LiPo battery for portable operation
5. **Multiple Rooms:** Expand to multi-room system with centralized admin

---

## Security Considerations

1. **Default Credentials:** Change WIFI_PASSWORD and ADMIN_PASSWORD in production
2. **HTTPS:** Consider ESP32 SSL/TLS for encrypted web traffic
3. **Fingerprint Storage:** R503 stores templates on-chip (not extractable)
4. **Access Logging:** Store authentication attempts in SPIFFS/SD card
5. **Session Management:** Implement secure session tokens

---

## Testing Checklist

- [ ] WiFi AP starts successfully
- [ ] QR code displays correctly on e-ink
- [ ] Web admin login works
- [ ] Password toggle updates display
- [ ] Fingerprint enrollment succeeds
- [ ] Fingerprint authentication works
- [ ] RGB LED shows correct colors
- [ ] RTC displays accurate time
- [ ] Schedule loads from JSON
- [ ] Buzzer tones play correctly
- [ ] Display updates every 45 seconds

---

**Document Version:** 1.0  
**Last Updated:** November 18, 2025  
**Project:** SOEN422 Final Project - Door Node
