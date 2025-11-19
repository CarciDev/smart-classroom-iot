# Weather Station Wiring Guide
## TTGO LoRa32 v1.6.1 Complete Connection Guide

---

## ⚠️ IMPORTANT NOTES BEFORE YOU START

1. **Power Off**: Always disconnect power before making wiring changes
2. **GPIO 0 Boot**: Don't press the BOOT button during power-on (GPIO 0 controls relay)
3. **External Pullups Required**: GPIO 34, 36, 39 have NO internal pullup resistors
4. **Common Ground**: All components must share a common ground with the TTGO board
5. **3.3V Logic**: ESP32 uses 3.3V logic - avoid 5V signals on input pins
6. **Check Relay Module**: Some relay modules need 5V control signals (may need level shifter)

---

## 📋 Complete Parts List

| Component | Quantity | Notes |
|-----------|----------|-------|
| TTGO LoRa32 v1.6.1 | 1 | Main board |
| E-Ink Display 2.7" | 1 | EK79686 Tri-Color (264x176) |
| DHT22 Sensor | 1 | Temperature/Humidity |
| PIR Motion Sensor | 1 | HC-SR501 |
| Sound Sensor | 1 | KY-038 Microphone Module |
| Push Buttons | 2 | Good/Bad rating |
| Buzzer | 1 | Passive or active |
| Relay Module | 1 | 5V or 3.3V type |
| DC Motor/Fan | 1 | Controlled by relay |
| **Resistors:** | | |
| 4.7kΩ Resistor | 1 | DHT22 pullup |
| 10kΩ Resistors | 2 | Button pullups |
| 100Ω Resistor | 1 | Buzzer current limiting |
| **Wiring:** | | |
| Jumper Wires | 30+ | Male-to-female, male-to-male |
| Breadboard | 1 | For connections |
| Power Supply | 1 | 5V 2A recommended |

---

## 🔌 Pin Connection Tables

### E-Ink Display (Software SPI)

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

**Notes:**
- GPIO 35 is input-only, perfect for BUSY signal
- Software SPI allows flexible pin assignment
- Display refresh takes ~15 seconds

### DHT22 Temperature/Humidity Sensor

| DHT22 Pin | TTGO GPIO | Component | Wire Color |
|-----------|-----------|-----------|------------|
| **VCC** (+) | 3.3V | - | Red |
| **DATA** | GPIO 22 | 4.7kΩ to 3.3V | Yellow |
| **GND** (-) | GND | - | Black |

**Critical:** Add 4.7kΩ pullup resistor between DATA (GPIO 22) and 3.3V

DHT22 Wiring Diagram:
```
3.3V -----------------+
                      |
                   4.7kΩ Pullup
                      |
DHT22 DATA ----+-----+----- GPIO 22

DHT22 VCC  --------------- 3.3V
DHT22 GND  --------------- GND
```

### PIR Motion Sensor (HC-SR501)

| PIR Pin | TTGO GPIO | Notes |
|---------|-----------|-------|
| **VCC** | 5V or 3.3V | Check module specs |
| **OUT** | GPIO 25 | Digital signal |
| **GND** | GND | Ground |

**Notes:**
- Most HC-SR501 modules work with 5V or 3.3V power
- Output is 3.3V compatible (safe for ESP32)
- Has adjustable sensitivity and delay potentiometers
- Typical detection range: 3-7 meters

### Sound Sensor (KY-038 Microphone Module)

| KY-038 Pin | TTGO GPIO | Notes |
|------------|-----------|-------|
| **+** (VCC) | 3.3V or 5V | Power (5V recommended for better range) |
| **G** (GND) | GND | Ground |
| **AO** (Analog) | GPIO 36 (ADC1_CH0) | Analog output - use this |
| **DO** (Digital) | Not connected | Digital output (not used) |

**Notes:**
- Using **AO (Analog Output)** for variable sound level readings
- DO (Digital Output) is not connected - it only provides ON/OFF threshold
- GPIO 36 is input-only, ADC1 channel (WiFi-safe)
- Reads 0-4095 (12-bit ADC)
- **Sensitivity adjustment**: Use the potentiometer on KY-038 to adjust microphone sensitivity
- **Power**: KY-038 works with 3.3V but 5V provides better signal range
- Not calibrated for actual dB measurements (relative sound levels only)

### Button 1 (GOOD Rating)

```
Button Wiring with External Pullup:

                    3.3V
                     |
                   [10kΩ]
                     |
Button 1 ----+-------+----- GPIO 34
             |
            GND
```

| Connection | TTGO GPIO | Component |
|------------|-----------|-----------|
| Button terminal 1 | GPIO 34 | With 10kΩ to 3.3V |
| Button terminal 2 | GND | Ground |

**Critical:** GPIO 34 is input-only and has NO internal pullup - external 10kΩ resistor required!

### Button 2 (BAD Rating)

```
Button Wiring with External Pullup:

                    3.3V
                     |
                   [10kΩ]
                     |
Button 2 ----+-------+----- GPIO 39
             |
            GND
```

| Connection | TTGO GPIO | Component |
|------------|-----------|-----------|
| Button terminal 1 | GPIO 39 | With 10kΩ to 3.3V |
| Button terminal 2 | GND | Ground |

**Critical:** GPIO 39 is input-only and has NO internal pullup - external 10kΩ resistor required!

### Buzzer

```
Buzzer Wiring:

GPIO 2 ----[100Ω]---- Buzzer (+)
                      Buzzer (-) ---- GND
```

| Connection | TTGO GPIO | Component |
|------------|-----------|-----------|
| Buzzer positive (+) | GPIO 2 | Through 100Ω resistor |
| Buzzer negative (-) | GND | Direct connection |

**Notes:**
- 100Ω resistor limits current
- Works with passive or active buzzers
- PWM tone generation for frequency control

### Relay Module (DC Motor/Fan Control) - SRD-05VDC-SL-C

**Control Side (Low Voltage):**
| Relay Pin | TTGO GPIO | Notes |
|-----------|-----------|-------|
| **VCC** (or DC+) | 5V | Relay coil power |
| **GND** (or DC-) | GND | Ground |
| **IN** (or S) | GPIO 0 | Control signal from ESP32 |

**Load Side (High Current - Screw Terminals):**
| Terminal | Connection | Description |
|----------|------------|-------------|
| **COM** (Common) | DC Motor RED wire | Common pole (always connected) |
| **NO** (Normally Open) | External Power Supply + | Connects when relay activated |
| **NC** (Normally Close) | Not used | Disconnects when relay activated |

**DC Motor Wiring for SRD-05VDC-SL-C:**
```
External Power Supply (6-12V DC for motor):
    (+) -----> Relay NO (Normally Open terminal)
    (-) -----> DC Motor BLACK wire

DC Motor:
    RED wire -----> Relay COM (Common terminal)
    BLACK wire ---> Power Supply (-)

When relay activates: 
    NO closes → Current flows: Power(+) → NO → COM → Motor(RED) → Motor(BLACK) → Power(-)
```

**Step-by-Step Motor Connection:**
1. **Screw terminal side** (usually blue terminals):
   - Insert Motor RED wire into COM terminal, tighten screw
   - Insert Power Supply positive (+) wire into NO terminal, tighten screw
   - Leave NC terminal empty
2. **Motor BLACK wire** connects to Power Supply negative (-)
3. **Control side pins** (3-pin header):
   - VCC → TTGO 5V
   - GND → TTGO GND  
   - IN → TTGO GPIO 0

**CRITICAL WARNINGS:**
1. **GPIO 0 is the BOOT button pin** - don't hold BOOT button during power-on or relay will prevent booting
2. **SRD-05VDC-SL-C is Active-HIGH** - relay activates when GPIO 0 is HIGH (3.3V signal is sufficient)
3. **Motor voltage**: Use 5V-12V DC external power supply matching your motor specifications (NOT from TTGO!)
4. **Electrical isolation**: Relay provides isolation between ESP32 (3.3V/5V) and motor power circuit
5. **Polarity matters**: RED to COM, BLACK to power negative ensures correct motor direction

```
Complete SRD-05VDC-SL-C Relay Wiring:

TTGO Control Side:
GPIO 0 -------------- Relay IN (Signal)
GND ----------------- Relay GND (DC-)
5V ------------------ Relay VCC (DC+)

DC Motor Load Side (Screw Terminals):
External Power (+) -- Relay NO (Normally Open)
Relay COM ----------- DC Motor RED wire
DC Motor BLACK ------ External Power (-)

Circuit Flow When Active:
Power(+) → NO → COM → Motor(RED) → Motor(BLACK) → Power(-)
```

### LoRa Radio (Built-in, Pre-wired)

**The LoRa radio (SX1276/1278) is pre-soldered on the TTGO board and internally connected. You cannot access or wire these pins - they are already connected internally.**

**Important Notes:**
- LoRa radio is already soldered on TTGO board
- **Antenna must be connected** before use (prevents damage)
- Internal pins are not accessible on your GPIO headers
- No wiring required - just connect antenna and configure in software
- Supports 433/868/915 MHz (configured in software)

---

## 🎨 Visual Wiring Diagram

```
                    TTGO LoRa32 v1.6.1
                   ┌─────────────────┐
                   │                 │
        E-INK ────│  13,4,14,15    │
        DISPLAY   │  12,35         │
                   │                 │
        DHT22 ────│  22 (+ 4.7kΩ)  │
                   │                 │
        PIR ──────│  25             │
                   │                 │
        SOUND ────│  36 (ADC1_CH0)  │
                   │                 │
        BTN1 ────│  34 (+ 10kΩ)   │
                   │                 │
        BTN2 ────│  39 (+ 10kΩ)   │
                   │                 │
        BUZZER ──│  2 (+ 100Ω)    │
                   │                 │
        RELAY ───│  0 (BOOT)       │
                   │                 │
        LoRa ────│  Built-in       │  (Pre-wired)
        Antenna  │  (see docs)     │
                   │                 │
                   │  3.3V  5V  GND  │  ← Power Rails
                   └─────────────────┘
```

---

## 🔧 Step-by-Step Assembly Instructions

### Step 1: Prepare Breadboard Power Rails
1. Connect TTGO 3.3V pin to breadboard positive rail
2. Connect TTGO 5V pin to second breadboard positive rail (if needed)
3. Connect TTGO GND to breadboard negative rail
4. **Test with multimeter**: Verify voltage on rails

### Step 2: Install Pull-up Resistors
1. **DHT22**: Place 4.7kΩ resistor between 3.3V rail and GPIO 22 connection point
2. **Button 1**: Place 10kΩ resistor between 3.3V rail and GPIO 34 connection point
3. **Button 2**: Place 10kΩ resistor between 3.3V rail and GPIO 39 connection point

### Step 3: Connect Sensors
1. **DHT22**:
   - VCC → 3.3V rail
   - DATA → GPIO 22 (with pullup already in place)
   - GND → GND rail

2. **PIR Sensor**:
   - VCC → 5V or 3.3V (check module)
   - OUT → GPIO 25
   - GND → GND rail

3. **Sound Sensor (KY-038)**:
   - + (VCC) → 5V rail (or 3.3V)
   - G (GND) → GND rail
   - AO (Analog) → GPIO 36
   - DO → Not connected

### Step 4: Connect User Interface
1. **Button 1** (GOOD):
   - One terminal → GPIO 34 (with pullup already in place)
   - Other terminal → GND rail

2. **Button 2** (BAD):
   - One terminal → GPIO 39 (with pullup already in place)
   - Other terminal → GND rail

3. **Buzzer**:
   - Positive (+) → GPIO 2 through 100Ω resistor
   - Negative (-) → GND rail

### Step 5: Connect E-Ink Display
Follow table above, using suggested wire colors for easy identification:
- 9 connections total (VCC, GND, 7 control pins)
- Double-check CS, DC, RST assignments
- BUSY goes to GPIO 35 (input-only is OK)

### Step 6: Connect SRD-05VDC-SL-C Relay Module (Final Step)

**A. Control Side (3-pin header - connect to TTGO):**
1. **VCC** (or DC+) → 5V rail on breadboard
2. **GND** (or DC-) → GND rail on breadboard
3. **IN** (or S for Signal) → GPIO 0 on TTGO

**B. Load Side (Blue screw terminals - connect motor):**
1. **Locate the 3 screw terminals** - usually labeled COM, NO, NC
2. **Insert Motor RED wire into COM terminal**:
   - Loosen screw with small screwdriver
   - Insert RED wire fully into terminal
   - Tighten screw firmly
3. **Insert External Power (+) wire into NO terminal**:
   - Use power supply matching your motor (5V-12V DC)
   - Tighten screw firmly
4. **Leave NC terminal empty** (not used)
5. **Connect Motor BLACK wire to Power Supply (-)**:
   - Direct connection outside relay
   - Ensures common ground

**⚠️ Safety Checks Before Powering On:**
- [ ] Motor RED wire is in COM terminal (not NO or NC)
- [ ] External power (+) is in NO terminal
- [ ] Motor BLACK connects to external power (-)
- [ ] Relay VCC goes to 5V (not 3.3V)
- [ ] Test with multimeter: COM-NO should be OPEN when relay off
- [ ] Motor voltage matches your power supply (check motor label)
- [ ] Don't hold BOOT button during power-on (GPIO 0 interference)

**Testing the Relay:**
1. Power on TTGO → Relay should click ON briefly (5-second test)
2. Listen for audible "click" from relay
3. LED on relay module should light up when active
4. Motor should spin for 5 seconds then stop

### Step 7: Final Checks
- [ ] All components have power (3.3V or 5V)
- [ ] All components share common ground
- [ ] No loose connections
- [ ] Pullup resistors in place for buttons and DHT22
- [ ] LoRa antenna connected
- [ ] No short circuits (check with multimeter)
- [ ] GPIO 0 (relay) is not pulled LOW during boot

---

## ⚡ Power Requirements

| Component | Voltage | Current | Notes |
|-----------|---------|---------|-------|
| TTGO LoRa32 | 5V USB or 3.7V LiPo | ~150mA idle, 250mA LoRa TX | |
| E-Ink Display | 3.3V | ~30mA during refresh only | Static display = 0mA |
| DHT22 | 3.3V | 1-2mA | |
| PIR Sensor | 5V or 3.3V | <100μA idle, ~3mA active | |
| Sound Sensor | 3.3V | ~5mA | |
| Buzzer | 3.3V | 30-50mA | |
| Relay Module | 5V | 15-30mA coil | |
| Fan | External | Varies | **Use external power supply!** |

**Recommended Power Supply**: 5V 2A USB adapter or LiPo battery (2000+ mAh)

---

## 🧪 Testing Procedure

### Test 1: Power & LEDs
1. Connect only TTGO to USB
2. Built-in LED should light up
3. Check voltage on breadboard rails with multimeter

### Test 2: Upload Test Code
1. Upload the weather station test code
2. Open Serial Monitor (115200 baud)
3. Watch initialization sequence
4. Fan should run for 5 seconds

### Test 3: Individual Sensors
1. **DHT22**: Should display temperature/humidity in serial output
2. **PIR**: Wave hand in front, check motion count
3. **Sound**: Clap or talk, observe noise level changes
4. **Buttons**: Press each, should see "GOOD" or "BAD" in serial + hear buzzer

### Test 4: Display
1. Wait for 30-second display update (testing mode)
2. Should show comfort score and sensor readings
3. Takes ~15 seconds to refresh

### Test 5: LoRa
1. Check serial monitor for "LoRa packet transmitted successfully"
2. Occurs every 60 seconds

---

## 🐛 Troubleshooting Guide

### Problem: "DHT22 read failed"
- **Check**: 4.7kΩ pullup resistor between DATA and 3.3V
- **Check**: Wiring connections (VCC, DATA, GND)
- **Try**: Swap DHT22 sensor (may be defective)

### Problem: Buttons don't work
- **Check**: 10kΩ pullup resistors to 3.3V
- **Check**: GPIO 34 and 39 are input-only pins
- **Test**: Use multimeter - pin should read 3.3V when not pressed, 0V when pressed

### Problem: "LoRa initialization failed"
- **Check**: Antenna is connected
- **Check**: Correct frequency for your region (915 MHz US, 868 MHz EU)
- **Note**: Can continue without LoRa for testing

### Problem: Display not updating
- **Check**: All 9 wires connected (VCC, GND, 7 control pins)
- **Check**: Correct pin assignments in code
- **Wait**: Display refresh takes ~15 seconds
- **Try**: Power cycle the board

### Problem: DC Motor doesn't turn on (SRD-05VDC-SL-C)
- **Listen**: Do you hear relay "click" during 5-second test?
  - **YES, clicks but motor doesn't spin**:
    - Check motor RED wire is in COM terminal (not NO or NC)
    - Check external power (+) is in NO terminal
    - Check motor BLACK connects to external power (-)
    - Test motor directly: connect RED to power (+), BLACK to power (-) - should spin
    - Verify external power supply is ON and voltage matches motor
  - **NO click sound**:
    - Check relay VCC connected to 5V (not 3.3V)
    - Check relay GND connected to GND
    - Check relay IN connected to GPIO 0
    - Check relay LED lights up during test (if LED present)
    - Try swapping relay module (may be defective)
- **Motor spins continuously**: GPIO 0 stuck HIGH - check wiring or code
- **Motor spins backwards**: Swap RED and BLACK wires

### Problem: Relay clicks but motor has no power
- **Check**: External power supply is plugged in and turned on
- **Measure**: Voltage at relay NO terminal when relay is ON (should match power supply)
- **Measure**: Continuity from relay COM to motor RED wire
- **Check**: Motor BLACK wire connected to power supply negative (-)
- **Test**: Bypass relay - connect motor RED directly to power (+), should spin

### Problem: Board won't boot / constant reset
- **Check**: GPIO 0 is not pulled LOW during boot
- **Try**: Disconnect relay temporarily
- **Check**: No short circuits on power rails

### Problem: "Brownout detector" resets
- **Cause**: Insufficient power supply current
- **Solution**: Use 2A USB power adapter (not computer USB port)
- **Check**: No loose connections causing voltage drops

---

## 📝 Configuration Notes

### Relay Type Configuration

**Your SRD-05VDC-SL-C is Active-HIGH** - no code changes needed!

In `WeatherStation.h`, line 64:
```cpp
#define RELAY_ACTIVE_HIGH true  // Correct for SRD-05VDC-SL-C
```
- **Active-HIGH** (SRD-05VDC-SL-C): Relay activates when GPIO 0 is HIGH - ✅ Default setting
- **Active-LOW** (some other modules): Relay activates when GPIO 0 is LOW - change to `false` if needed

### LoRa Frequency
In `WeatherStation.h`, line 67:
```cpp
#define LORA_FREQUENCY 915.0    // MHz (use 868.0 for EU, 915.0 for US)
```
- **US/Canada/South America**: 915 MHz
- **Europe/India/Russia**: 868 MHz
- **Asia/Australia**: 433 MHz

### Display Update Interval
In `WeatherStation.h`, line 53:
```cpp
#define DISPLAY_UPDATE_INTERVAL 30000  // milliseconds (30 seconds for testing)
```
- **Current setting**: 30 seconds (30,000 ms) for testing
- **Production recommendation**: 3 minutes (180,000 ms) for e-ink longevity
- Faster updates allow quick testing but may reduce display lifespan over time

---

## 📚 Additional Resources

- **TTGO LoRa32 Pinout**: See `WeatherStation.h` header comments
- **DHT22 Datasheet**: [Adafruit DHT22 Guide](https://learn.adafruit.com/dht)
- **HC-SR501 PIR**: Adjust sensitivity pots for optimal detection
- **E-Ink Display**: [Adafruit EPD Guide](https://learn.adafruit.com/adafruit-2-7-eink-display-breakouts-and-shields)
- **LoRa Basics**: [RadioLib Documentation](https://github.com/jgromes/RadioLib)

---

**Created**: November 17, 2025  
**Board**: TTGO LoRa32 v1.6.1  
**Project**: Weather Station Environmental Monitor

---

✅ **You're ready to wire up your weather station! Take your time and double-check each connection.**
