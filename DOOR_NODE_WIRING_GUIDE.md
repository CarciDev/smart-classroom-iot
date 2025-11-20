# Door Node Wiring Guide

## TTGO LoRa32 Door Node - Complete Wiring Documentation

This guide provides comprehensive wiring instructions for the **Door Node** system, which displays room status and authentication information on a 2.7" tri-color eInk display.

---

## 📋 Table of Contents

1. [Components Required](#components-required)
2. [Pin Assignment Summary](#pin-assignment-summary)
3. [E-Ink Display Wiring](#e-ink-display-wiring)
4. [RTC DS1307 Wiring](#rtc-ds1307-wiring)
5. [Status LED Wiring](#status-led-wiring)
6. [Mode Button Wiring](#mode-button-wiring)
7. [Buzzer Wiring](#buzzer-wiring)
8. [Optional Door Sensor Wiring](#optional-door-sensor-wiring)
9. [Power Considerations](#power-considerations)
10. [Testing Checklist](#testing-checklist)

---

## 🔧 Components Required

### Essential Components
| Component | Quantity | Notes |
|-----------|----------|-------|
| TTGO LoRa32 V1 | 1 | ESP32 with LoRa module |
| 2.7" Tri-Color E-Ink Display | 1 | Adafruit 2.7" (264x176) |
| **Arduino Nano** | 1 | Offloads RTC, RGB LED, Buzzer (see NANO_SETUP.md) |
| DS1307 RTC Module | 1 | Connected to Arduino Nano (I2C) with CR2032 battery |
| **R503 Fingerprint Sensor** | 1 | Rugged panel mount with bi-color LED ring, MX1.0-6P connector |
| RGB LED (Common Cathode) | 1 | Connected to Arduino Nano (not TTGO) |
| Passive Buzzer | 1 | 5V compatible |
| CR2032 Battery | 1 | For RTC backup |

### Resistors & Passive Components
| Component | Value | Quantity | Purpose |
|-----------|-------|----------|---------|
| Resistor | 220Ω | 3 | RGB LED current limiting (one per color) |
| Resistor | 100Ω | 1 | Buzzer current limiting |
| Resistor | 10kΩ | 1 | Door sensor pull-up (if using optional door sensor) |

### Optional Components
| Component | Purpose |
|-----------|---------|
| Magnetic Door Sensor (Reed Switch) | Detect door open/closed (not required for current design) |
| MX1.0-6P Connector Cable | Pre-made cable for R503 sensor (alternative to direct wiring) |
| Active Buzzer | Simpler audio feedback (alternative to passive buzzer) |

### Wiring Supplies
- Jumper wires (Male-Male, Male-Female)
- Breadboard (for prototyping)
- Soldering iron & solder (for permanent installation)
- Heat shrink tubing
- Wire stripper/cutter

---

## 📍 Pin Assignment Summary

### Complete GPIO Pin Map

| GPIO | Function | Type | Component | Notes |
|------|----------|------|-----------|-------|
| **0** | FINGERPRINT_TX | Output (UART TX2) | R503 RXD (Pin 4) | ⚠️ BOOT pin - don't hold LOW at power-on! |
| **2** | Buzzer | Output (PWM) | Passive Buzzer | 100Ω resistor |
| **4** | EPD_SCK | Output | E-Ink Display | Software SPI Clock |
| **12** | EPD_RESET | Output | E-Ink Display | Display Reset |
| **13** | EPD_MOSI | Output | E-Ink Display | Software SPI Data |
| **14** | EPD_DC | Output | E-Ink Display | Data/Command Select |
| **15** | EPD_CS | Output | E-Ink Display | Chip Select |
| **21** | NANO_RX | Input (UART1) | Arduino Nano TX | UART RX from Nano |
| **22** | NANO_TX | Output (UART1) | Arduino Nano RX | UART TX to Nano |
| **39** | FINGERPRINT_RX | Input-Only (UART RX2) | R503 TXD (Pin 3) | Serial data from sensor |

| **34** | Door Sensor | Input-Only | Door Sensor (Optional) | Requires 10kΩ external pullup |
| **35** | EPD_BUSY | Input-Only | E-Ink Display | Monitors display ready |

### Reserved/Unavailable Pins
- **GPIO 0**: BOOT pin - Used for fingerprint sensor TX (⚠️ don't hold LOW during power-on!)
- **GPIO 5**: LoRa module SS (Slave Select)
- **GPIO 18**: LoRa module SCK
- **GPIO 27**: LoRa module MOSI (reserved for future LoRa use)
- **GPIO 32, 33**: Not available on this TTGO board variant
- **GPIO 36, 39**: Input-only pins (no internal pull-ups, require external pull-ups if used)

**Note on Pin Selection:**
- GPIO 0 used for R503 TX (safe after boot, but cannot be held LOW at power-on)
- GPIO 23 used for R503 RX (freed from button - now web-controlled system)
- GPIO 19 used for RTC SCL (LoRa MISO not needed with LoRa disabled)
- GPIO 34 available for optional door sensor (input-only with 10kΩ external pullup)
- When enabling LoRa in the future, RTC must be moved to software I2C or different pins

--

## 🖥️ E-Ink Display Wiring

### Display: Adafruit 2.7" Tri-Color E-Ink (ThinkInk 270 Tricolor Z70 / EK79686)

**Connection Type**: Software SPI  
**Display Resolution**: 264 x 176 pixels  
**Colors**: Black, Red/Orange, White

### Pin Connections

| Display Pin | TTGO GPIO | Function | Wire Color Suggestion |
|-------------|-----------|----------|----------------------|
| **VCC** | 3.3V | Power | Red |
| **GND** | GND | Ground | Black |
| **MOSI** | GPIO 13 | Data Out | Orange |
| **SCK** | GPIO 4 | Clock | Yellow |
| **DC** | GPIO 14 | Data/Command | Green |
| **CS** (ECS) | GPIO 15 | Chip Select | Blue |
| **RST** | GPIO 12 | Reset | Purple |
| **BUSY** | GPIO 35 | Busy Signal (Input) | Gray |
| **SRCS** | Not Connected | SRAM (not used) | - |

### Wiring Diagram (Text-Based)

```
E-Ink Display (2.7")          TTGO LoRa32
┌──────────────────┐          ┌──────────────┐
│                  │          │              │
│  VCC  ●──────────┼──────────┤ 3.3V         │
│  GND  ●──────────┼──────────┤ GND          │
│  MOSI ●──────────┼──────────┤ GPIO 13      │
│  SCK  ●──────────┼──────────┤ GPIO 4       │
│  DC   ●──────────┼──────────┤ GPIO 14      │
│  CS   ●──────────┼──────────┤ GPIO 15      │
│  RST  ●──────────┼──────────┤ GPIO 12      │
│  BUSY ●──────────┼──────────┤ GPIO 35      │
│                  │          │              │
└──────────────────┘          └──────────────┘
```

**Notes:**
- GPIO 35 is input-only, perfect for BUSY signal
- Software SPI allows flexible pin assignment
- Display refresh takes ~15 seconds
- **Power**: Use **3.3V**, NOT 5V (will damage display)
- **Cable Length**: Keep wires under 15cm for reliable SPI communication

---

## 🎛️ Arduino Nano Controller (RTC, RGB LED, Buzzer Offload)

### Architecture: TTGO ⟷ Arduino Nano (UART Communication)

**Why Arduino Nano?** The TTGO LoRa32 has limited GPIO pins. To free up pins for the fingerprint sensor and e-ink display, we offload RTC, RGB LED, and buzzer control to an Arduino Nano. The Nano communicates with the TTGO via UART serial.

**Communication Protocol**: Simple text commands over UART (9600 baud)  
**Components on Nano**: DS1307 RTC, RGB LED (3 pins), Passive Buzzer

### Pin Connections (TTGO ⟷ Nano)

| TTGO GPIO | Arduino Nano Pin | Function | Wire Color |
|-----------|------------------|----------|------------|
| GPIO 21 | D1 (TX) | UART RX (from Nano) | Blue |
| GPIO 22 | D0 (RX) | UART TX (to Nano) | Yellow |
| GND | GND | Common Ground | Black |
| 5V | 5V/VIN | Power | Red |

### Wiring Diagram

```
TTGO LoRa32              Arduino Nano
┌──────────────┐         ┌──────────────────┐
│              │         │                  │
│  GPIO 21 ●───┼─────────┤ D1 (TX)          │  Blue
│  GPIO 22 ●───┼─────────┤ D0 (RX)          │  Yellow
│  GND     ●───┼─────────┤ GND              │  Black
│  5V      ●───┼─────────┤ 5V/VIN           │  Red
│              │         │                  │
│              │         │  [DS1307 RTC]    │
│              │         │  [RGB LED]       │
│              │         │  [Buzzer]        │
└──────────────┘         └──────────────────┘
```

### Components on Arduino Nano

**See TTGO_NANO_WIRING.md and NANO_SETUP.md for complete Nano wiring details:**
- **DS1307 RTC**: Connected to Nano's I2C (A4/A5)
- **RGB LED**: Connected to Nano's PWM pins (D9=Red, D10=Green, D11=Blue)
- **Passive Buzzer**: Connected to Nano's D3

### UART Commands (TTGO → Nano)

| Command | Description | Example | Response |
|---------|-------------|---------|----------|
| `RGB:r,g,b\n` | Set RGB LED | `RGB:255,0,0\n` | `OK\n` |
| `TIME:GET\n` | Get RTC time | `TIME:GET\n` | `TIME:2025-11-19 14:30:00\n` |
| `TIME:SET,timestamp\n` | Set RTC time | `TIME:SET,1700412600\n` | `OK\n` |
| `BUZZ:freq,dur\n` | Play buzzer | `BUZZ:2000,100\n` | `OK\n` |
| `BUZZ:OFF\n` | Stop buzzer | `BUZZ:OFF\n` | `OK\n` |
| `PING\n` | Test connection | `PING\n` | `PONG\n` |

### Important Notes
- **UART1 on TTGO**: Uses hardware UART1 (not default Serial)
- **Baud Rate**: 9600 (reliable for short distances)
- **Cable Length**: Keep under 30cm for reliable serial communication
- **Power**: Nano powered from TTGO 5V rail (ensure adequate current)
- **Firmware**: Upload `arduino_nano_rtc_rgb/arduino_nano_rtc_rgb.ino` to Nano before connecting

---

## 💡 RGB Status LED (On Arduino Nano)

### RGB LED Configuration

**Location**: Connected to **Arduino Nano** (not TTGO directly)  
**Control**: TTGO sends UART commands to Nano, Nano controls LED  
**Purpose**: Multi-color visual room state indicator

**See NANO_SETUP.md for complete RGB LED wiring on the Nano side.**

### Nano RGB LED Pins

| RGB LED Pin | Arduino Nano Pin | Function | Notes |
|-------------|------------------|----------|-------|
| Red (+) | D9 (PWM) | Red Channel | 220Ω resistor |
| Green (+) | D10 (PWM) | Green Channel | 220Ω resistor |
| Blue (+) | D11 (PWM) | Blue Channel | 220Ω resistor |
| Common Cathode (-) | GND | Ground | Longest pin |

### Control from TTGO

The TTGO sends RGB commands via UART:

```cpp
// Example: Set LED to red
nano->setRGB(255, 0, 0);

// Example: Set LED to green (available)
nano->setRGB(0, 255, 0);

// Example: Turn off LED
nano->setRGB(0, 0, 0);
```

### RGB LED Color Mapping

| Room State | RGB Color | PWM Values (R, G, B) | Pattern | Description |
|------------|-----------|---------------------|---------|-------------|
| **Available** | Green | (0, 255, 0) | Solid ON | Room vacant, comfortable |
| **In Session** | Blue | (0, 0, 255) | Solid ON | Class in progress |
| **Warning** | Yellow/Orange | (255, 128, 0) | Slow Blink (1s) | Uncomfortable conditions |
| **Alert** | Red | (255, 0, 0) | Fast Blink (250ms) | Critical alert |
| **No Signal** | Off | (0, 0, 0) | OFF | No data received |

**Additional Color Options:**
- **Purple** (In Session + Warning): (128, 0, 255)
- **Cyan** (Available + Cool): (0, 255, 255)
- **White** (All systems OK): (255, 255, 255)

### PWM Configuration for RGB LED

```cpp
// PWM Channel Assignments
#define PWM_CHANNEL_RED   0
#define PWM_CHANNEL_GREEN 1
#define PWM_CHANNEL_BLUE  2

// PWM Settings
#define PWM_FREQUENCY 5000  // 5kHz
#define PWM_RESOLUTION 8    // 8-bit (0-255)

// GPIO Pins
#define RGB_RED_PIN   26
#define RGB_GREEN_PIN 25
#define RGB_BLUE_PIN  22

void setupRGBLED() {
  ledcSetup(PWM_CHANNEL_RED, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_GREEN, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_BLUE, PWM_FREQUENCY, PWM_RESOLUTION);
  
  ledcAttachPin(RGB_RED_PIN, PWM_CHANNEL_RED);
  ledcAttachPin(RGB_GREEN_PIN, PWM_CHANNEL_GREEN);
  ledcAttachPin(RGB_BLUE_PIN, PWM_CHANNEL_BLUE);
}

void setRGBColor(uint8_t red, uint8_t green, uint8_t blue) {
  ledcWrite(PWM_CHANNEL_RED, red);
  ledcWrite(PWM_CHANNEL_GREEN, green);
  ledcWrite(PWM_CHANNEL_BLUE, blue);
}
```

---

## 🔐 R503 Fingerprint Sensor Wiring

### R503 Rugged Panel Mount Fingerprint Sensor with Bi-Color LED Ring

**Purpose**: Biometric authentication for door access control  
**Interface**: UART (TTL Serial)  
**Connector**: MX1.0-6P (6-pin, 1mm pitch)

### R503 Connector Pinout (MX1.0-6P)

| Pin # | Name | Description | TTGO GPIO | Wire Color | Notes |
|-------|------|-------------|-----------|------------|-------|
| **1** | **VCC** | Power Supply DC3.3V | 3.3V | Red | Sensor power (3.3V) |
| **2** | **GND** | Signal ground / Power ground | GND | Black | Common ground |
| **3** | **TXD** | Data output (TTL logical level) | GPIO 23 | Yellow | Sensor TX → ESP32 RX |
| **4** | **RXD** | Data input (TTL logical level) | GPIO 0 | Green | ESP32 TX → Sensor RX |
| **5** | **WAKEUP** | Finger Detection Signal | Not Connected | Blue | Optional interrupt |
| **6** | **3.3VT** | Touch induction power supply (DC3-6V) | 3.3V | White | Touch sensor power |

### Pin Connections Summary

| R503 Pin | Function | TTGO Connection | Notes |
|----------|----------|-----------------|-------|
| Pin 1 (VCC) | Power 3.3V | 3.3V rail | Main sensor power |
| Pin 2 (GND) | Ground | GND | Common ground |
| Pin 3 (TXD) | Sensor TX | **GPIO 39** (ESP32 RX2) | Serial data from sensor |
| Pin 4 (RXD) | Sensor RX | **GPIO 0** (ESP32 TX2) | ⚠️ BOOT pin! See warning below |
| Pin 5 (WAKEUP) | Finger detect | Not connected | Optional - can use GPIO 34 if needed |
| Pin 6 (3.3VT) | Touch power | 3.3V rail | Touch sensor power (can share with VCC) |

### Wiring Diagram

```
R503 Fingerprint Sensor        TTGO LoRa32 (UART2)
┌──────────────────┐           ┌──────────────┐
│  MX1.0-6P        │           │              │
│                  │           │              │
│  Pin 1 (VCC)   ●─┼───────────┤ 3.3V         │  Red wire
│  Pin 2 (GND)   ●─┼───────────┤ GND          │  Black wire
│  Pin 3 (TXD)   ●─┼───────────┤ GPIO 39 (RX2)│  Yellow wire (sensor → ESP32)
│  Pin 4 (RXD)   ●─┼───────────┤ GPIO 0 (TX2) │  Green wire (ESP32 → sensor)
│  Pin 5 (WAKEUP)●─┼─── N/C    │              │  Blue wire (optional)
│  Pin 6 (3.3VT) ●─┼───────────┤ 3.3V         │  White wire
│                  │           │              │
└──────────────────┘           └──────────────┘
```

### ⚠️ CRITICAL WARNING: GPIO 0 (BOOT PIN)

**GPIO 0 is the ESP32 BOOT pin!**

- **During power-on/reset**: GPIO 0 must be **HIGH** to boot normally
- **If held LOW during boot**: ESP32 enters bootloader/flash mode
- **For this application**: 
  - ✅ Safe to use for UART TX after boot completes
  - ⚠️ **Do NOT hold BOOT button during power-on** or code won't run
  - ⚠️ Keep sensor powered on (don't connect sensor power through a switch that's off at boot)

**Boot Sequence:**
1. Power on ESP32 (GPIO 0 is floating/HIGH)
2. ESP32 boots and runs code
3. Code initializes UART2 with GPIO 0 as TX
4. GPIO 0 now safely controls sensor communication

### UART Configuration

**Hardware**: ESP32 UART2  
**Baud Rate**: 57600 (R503 default)  
**Data Format**: 8N1 (8 data bits, no parity, 1 stop bit)

```cpp
// UART2 Configuration
#define FINGERPRINT_RX 39  // R503 TXD (Pin 3) → ESP32 RX (Input-only pin)
#define FINGERPRINT_TX 0   // R503 RXD (Pin 4) ← ESP32 TX (BOOT pin!)

HardwareSerial mySerial(2);  // Use UART2

void setup() {
  // Initialize UART2 for fingerprint sensor
  mySerial.begin(57600, SERIAL_8N1, FINGERPRINT_RX, FINGERPRINT_TX);
  
  // Initialize Adafruit Fingerprint library
  finger = new Adafruit_Fingerprint(&mySerial);
  
  if (finger->verifyPassword()) {
    Serial.println("✓ R503 fingerprint sensor found!");
  } else {
    Serial.println("✗ Sensor not detected");
  }
}
```

### Bi-Color LED Ring Control

The R503 has a built-in LED ring with **Red** and **Blue** LEDs for visual feedback.

**LED Control Modes:**
- `FINGERPRINT_LED_ON` - Solid color
- `FINGERPRINT_LED_OFF` - Turn off
- `FINGERPRINT_LED_FLASHING` - Blink pattern
- `FINGERPRINT_LED_BREATHING` - Fade in/out
- `FINGERPRINT_LED_GRADUAL_ON` - Slow fade in
- `FINGERPRINT_LED_GRADUAL_OFF` - Slow fade out

**LED Colors:**
- `FINGERPRINT_LED_RED` - Red (error/no match)
- `FINGERPRINT_LED_BLUE` - Blue (waiting/scanning)
- `FINGERPRINT_LED_PURPLE` - Purple/Magenta (both Red+Blue, success)

**Example Usage:**
```cpp
// Breathing blue while waiting for finger
finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

// Flash red on authentication failure
finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);

// Solid purple on success
finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
```

### Authentication Workflow

**Successful Match:**
1. User places finger on sensor
2. LED turns solid blue during scan
3. Template match found → LED flashes purple
4. Success tone plays (2000Hz → 2500Hz chirp)
5. Display shows "ACCESS GRANTED"
6. LED returns to breathing blue (ready state)

**No Match:**
1. User places finger on sensor
2. LED turns solid blue during scan
3. No template match → LED flashes red
4. Error tone plays (500Hz → 400Hz buzz)
5. Display shows "ACCESS DENIED"
6. LED returns to breathing blue (ready state)

### Fingerprint Capacity

- **Maximum fingerprints**: 127 (IDs 1-127)
- **Storage**: Non-volatile flash memory in sensor
- **Enrollment**: Requires 2 scans of same finger
- **Matching speed**: <1 second
- **False Accept Rate (FAR)**: <0.001%
- **False Reject Rate (FRR)**: <1%

### Physical Installation

**Sensor Mounting:**
- Panel mount design with threaded collar
- Drill hole diameter: 16mm
- Mount in door frame or wall
- Protect from rain/moisture (use gasket)
- Optimal height: 120-150cm from ground

**Cable Considerations:**
- MX1.0 connector is **small and delicate** (1mm pitch)
- Keep cable length under 1 meter for reliable UART
- Use shielded cable if running near AC power
- Strain relief on both ends to prevent connector damage

---

## 🔊 Buzzer Wiring

### Passive or Active Buzzer Configuration

**Purpose**: Audio feedback for authentication and button presses  
**Type**: Passive buzzer (requires PWM signal) or active buzzer

### Pin Connections

| Connection | TTGO GPIO | Component |
|------------|-----------|-----------|
| Buzzer positive (+) | GPIO 2 | Through 100Ω resistor |
| Buzzer negative (-) | GND | Direct connection |

### Wiring Diagram

```
Buzzer Wiring:

GPIO 2 ----[100Ω]---- Buzzer (+)
                      Buzzer (-) ---- GND
```

Or visually:
```
TTGO LoRa32                   Buzzer
┌──────────────┐              
│              │              ┌─────┐
│  GPIO 2  ●───┼──[100Ω]─────┤  +  │
│              │              │  -  │
│  GND     ●───┼──────────────┤     │
│              │              └─────┘
└──────────────┘
```

**Notes:**
- 100Ω resistor limits current
- Works with passive or active buzzers
- PWM tone generation for frequency control
- **Success Tone**: 2000Hz → 2500Hz (chirp)
- **Error Tone**: 500Hz → 400Hz (buzz)

---

## 🚪 Optional Door Sensor Wiring

### Magnetic Door Sensor (Reed Switch)

**Purpose**: Detect door open/closed state  
**Type**: Normally Open (NO) Reed Switch

### Pin Connections

| Component | TTGO GPIO | Notes |
|-----------|-----------|-------|
| Reed Switch Pin 1 | GPIO 34 | Input-only pin with 10kΩ external pullup |
| Reed Switch Pin 2 | GND | Ground reference |
| Pull-up Resistor | 10kΩ to 3.3V | **Required** - GPIO 34 has no internal pullup |

### Wiring Diagram

```
            3.3V
             │
            [10kΩ]  ← REQUIRED (no internal pullup on GPIO 34)
             │
GPIO 34 ●────┼────────[Reed Switch]────● GND
```

### Important Notes
- **Input-Only Pin**: GPIO 34 has NO internal pull-up resistor
- **External Pullup Required**: Must use 10kΩ resistor to 3.3V
- **No I2C Conflict**: GPIO 34 is separate from I2C pins (21/19)
- **Logic**: Closed door = HIGH (switch open), Open door = LOW (switch closed)
- **Magnet**: Mount magnet on door, sensor on frame (aligned when closed)


---

## ⚡ Power Considerations

### Power Supply Options

#### Option 1: USB Power (Development)
- Connect TTGO via micro-USB to computer or 5V USB adapter
- **Pros**: Simple, no battery management
- **Cons**: Requires cable, not portable

#### Option 2: LiPo Battery (Portable)
- Use 3.7V LiPo battery connected to JST connector on TTGO
- **Capacity**: 1000-2000mAh recommended
- **Runtime**: ~24-48 hours with 45-second display updates
- **Charging**: TTGO has built-in USB charging circuit

#### Option 3: Battery + Solar (Permanent Installation)
- 3.7V LiPo + 5V solar panel (via TP4056 charging module)
- **Ideal for**: Door-mounted outdoor installations
- **Maintenance-free**: Solar keeps battery topped up

### Power Consumption Estimate

| Component | Active Current | Sleep Current | Notes |
|-----------|---------------|---------------|-------|
| ESP32 | ~80-160mA | ~10µA (deep sleep) | Varies with WiFi/LoRa |
| E-Ink Display | ~30mA refresh | 0mA static | Only during 15s update |
| RTC DS1307 | 1.5mA | 1.5mA | Always on |
| LED | 10-20mA | 0mA | When illuminated |
| Total (active) | ~120-210mA | ~1.5mA | Without WiFi/LoRa |

**45-second update cycle**:
- Active: 15s refresh = ~200mA
- Idle: 30s = ~2mA
- **Average**: ~70mA continuous

**2000mAh battery runtime**: ~28 hours per charge

### Power Optimization Tips

1. **Increase display interval**: 3 minutes → 80 hours runtime
2. **Use deep sleep**: Between updates → weeks runtime
3. **Disable unused peripherals**: Turn off LED when not needed
4. **Lower CPU frequency**: 80MHz instead of 240MHz
5. **Disable LoRa radio**: Until needed

---

## ✅ Testing Checklist

### Pre-Power Checklist

- [ ] All connections verified against wiring diagrams
- [ ] No short circuits between power rails (test with multimeter)
- [ ] Display powered from 3.3V (NOT 5V)
- [ ] CR2032 battery installed in RTC module
- [ ] RGB LED resistors: 220Ω on GPIO 26 (Red), 25 (Green), 22 (Blue)
- [ ] RGB LED Common Cathode connected to GND
- [ ] Buzzer resistor (100Ω) in series with GPIO 2
- [ ] Button connected with proper polarity

### Initial Power-On Tests

1. **Power LED Check**
   - [ ] TTGO power LED illuminates (red)
   - [ ] No smoke or hot components

2. **Serial Monitor Test**
   - [ ] Open Serial Monitor (115200 baud)
   - [ ] Upload `main_door_node.cpp` using PlatformIO
   - [ ] Check for initialization messages
   - [ ] Verify "Door Node Ready!" message

3. **E-Ink Display Test**
   - [ ] Display clears to white (~15 seconds)
   - [ ] Initial STATUS screen renders correctly
   - [ ] Text is legible and centered
   - [ ] QR code displays in footer area
   - [ ] Red text appears for room ID (H967)

4. **RTC Test**
   - [ ] Serial output shows current time
   - [ ] Time persists after power cycle (battery test)
   - [ ] No "RTC not found" errors

5. **R503 Fingerprint Sensor Test**
   - [ ] Sensor initializes successfully (verifyPassword returns true)
   - [ ] Baud rate 57600 confirmed
   - [ ] LED ring lights up (breathing blue ready state)
   - [ ] Can enroll new fingerprint (run `test_fingerprint_enroll.cpp`)
   - [ ] Enrolled fingerprint authenticates successfully (run `test_fingerprint_match.cpp`)
   - [ ] LED feedback works: Blue (waiting), Purple (match), Red (no match)
   - [ ] LED patterns: Breathing, Flashing, Gradual on/off (run `test_fingerprint_led.cpp`)
   - [ ] Can delete fingerprints (run `test_fingerprint_delete.cpp`)

6. **RGB LED Test**
   - [ ] Red channel works (GPIO 26)
   - [ ] Green channel works (GPIO 25)
   - [ ] Blue channel works (GPIO 22)
   - [ ] Can produce mixed colors (Yellow, Purple, Cyan, White)
   - [ ] LED state changes with room state
   - [ ] Blinking patterns work (warning/alert)

7. **Buzzer Test**
   - [ ] Success chirp on boot
   - [ ] Button press triggers sound
   - [ ] Two-tone chirp audible

8. **Optional Door Sensor Test**
   - [ ] Sensor reads "CLOSED" when aligned
   - [ ] Sensor reads "OPEN" when separated
   - [ ] No interference with I2C communication

### Periodic Update Test

- [ ] Wait 45 seconds
- [ ] Display refreshes automatically
- [ ] Serial output shows "Periodic display update"
- [ ] Display content updates correctly

### Long-Term Tests

- [ ] Run for 1 hour: No crashes or hangs
- [ ] Run for 24 hours: Battery level stable (if battery-powered)
- [ ] Test room state changes: Occupancy, comfort levels display correctly

---

## 🛠️ Troubleshooting

### Display Issues

**Problem**: Display doesn't update
- Check 3.3V power connection (not 5V!)
- Verify all SPI pins (GPIO 4, 13, 14, 15, 12)
- Check BUSY pin (GPIO 35) connection
- Increase update timeout in code

**Problem**: Distorted or partial display
- Loose SPI connections (re-seat wires)
- Cable too long (keep under 15cm)
- Insufficient power supply (use external power, not USB)

### RTC Issues

**Problem**: "RTC not found"
- Check I2C connections (GPIO 21 SDA, GPIO 19 SCL)
- Verify RTC module power (5V or 3.3V depending on module)
- Run I2C scanner sketch to detect address
- Check for solder bridges on RTC module

**Problem**: Time resets on power cycle
- Install CR2032 battery in RTC module
- Check battery polarity and voltage (should be 3V)
- Replace old battery

### Fingerprint Sensor Issues

**Problem**: "Did not find fingerprint sensor"
- Check UART2 wiring: R503 Pin 3 (TXD) → GPIO 23, R503 Pin 4 (RXD) → GPIO 0
- Verify 3.3V power connections (Pin 1 VCC and Pin 6 3.3VT both to 3.3V)
- Ensure GND connected (Pin 2)
- Check baud rate is 57600
- Test with multimeter: VCC should show 3.3V, GND should be 0V
- Try swapping TX/RX connections (may be reversed)

**Problem**: Sensor detected but enrollment fails
- Ensure finger is clean and dry
- Press finger firmly on sensor (full contact)
- Complete both scans within timeout period
- Sensor may have wrong password - run password change example
- Check for interference on UART lines (keep away from power wires)

**Problem**: LED ring doesn't light up
- LED is built into sensor - if not working, sensor may be faulty
- Check 3.3VT power (Pin 6) - this powers the touch/LED subsystem
- Verify LED control commands in code (LEDcontrol function)
- Some R503 variants may not have LED ring - check product specs

**Problem**: GPIO 0 boot issues
- **Boot loop**: GPIO 0 held LOW at power-on - release BOOT button or disconnect sensor RXD temporarily
- **Won't enter flash mode**: Opposite problem - ensure sensor isn't driving GPIO 0 HIGH during boot
- **Solution**: Power on ESP32 first, then connect sensor power (if problematic)

**Problem**: False authentication (wrong fingerprint accepted)
- Lower security level in sensor settings (default is usually 3)
- Re-enroll problematic fingerprints with better quality scans
- Check for damaged sensor surface
- Verify sensor firmware version (older versions may have bugs)

### RGB LED Issues

**Problem**: RGB LED doesn't light at all
- Check common cathode connection to GND (longest pin)
- Verify LED polarity (common cathode vs common anode)
- Test each color with 3.3V directly (bypass ESP32)
- Ensure all three resistors (220Ω) are in place

**Problem**: Only some colors work
- Check individual GPIO connections (26=Red, 25=Green, 22=Blue)
- Test non-working channel with multimeter
- Verify PWM channel setup in code
- Try swapping LED pins to isolate faulty LED vs GPIO issue

**Problem**: Colors are wrong or dim
- Verify you have **Common Cathode** LED (not Common Anode)
- Check resistor values (should be 220Ω, not 1kΩ+)
- Increase PWM duty cycle (try 255 for full brightness)
- Ensure 3.3V power supply can provide enough current (~60mA for white)

**Problem**: LED works but wrong colors display
- GPIO pins may be swapped - verify Red=26, Green=25, Blue=22
- Check code RGB values match your LED's color order
- Some RGB LEDs have different pin orders (RGB vs GRB vs BGR)

**Problem**: Buzzer doesn't sound
- Verify buzzer type (passive requires PWM, active requires simple HIGH/LOW)
- Check resistor (100Ω)
- Test buzzer with 3.3V directly
- Ensure GPIO 2 is LOW during boot

---

## 📚 Additional Resources

- [Adafruit E-Ink Display Guide](https://learn.adafruit.com/adafruit-eink-display-breakouts)
- [DS1307 RTC Datasheet](https://www.analog.com/en/products/ds1307.html)
- [ESP32 Pinout Reference](https://randomnerdtutorials.com/esp32-pinout-reference-gpios/)
- [TTGO LoRa32 Schematic](https://github.com/LilyGO/TTGO-LORA32)

---

## 📝 Version History

- **v1.0** (2025-11-18): Initial Door Node wiring guide
  - E-Ink display, RTC, LED, button, buzzer, optional door sensor
  - Power considerations and testing procedures
- **v2.0** (2025-11-18): Major redesign - Web-based control system
  - Removed physical button (GPIO 23) - now web-controlled
  - Added R503 fingerprint sensor with MX1.0-6P connector pinout
  - GPIO 23 now UART RX for fingerprint sensor (Pin 3 TXD)
  - GPIO 0 now UART TX for fingerprint sensor (Pin 4 RXD) - BOOT pin warning added
  - Added bi-color LED ring control documentation
  - Added fingerprint enrollment/authentication workflow
  - Updated pin assignment table with UART2 configuration
  - Added troubleshooting for fingerprint sensor and GPIO 0 boot issues

---

## ⚠️ Safety Notes

1. **ESD Protection**: Handle E-Ink display and ESP32 with care (anti-static wrist strap recommended)
2. **Power Rating**: Do not exceed 3.3V on display or ESP32 GPIOs
3. **Current Limits**: Each GPIO pin max 40mA (use resistors!)
4. **Soldering**: Use proper ventilation and eye protection
5. **Battery Safety**: Do not short LiPo batteries, avoid puncture/heat

---

**Document Status**: Complete and ready for use  
**Last Updated**: November 18, 2025  
**Maintained by**: SOEN422 Project Team
