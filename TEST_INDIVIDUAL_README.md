# Individual Component Testing Guide

Test each component separately on your second TTGO board to verify wiring before connecting everything together.

## 📁 Test Files Location

All test files are in the `test/` folder:
- `test_dht22.cpp` - DHT22 Temperature/Humidity
- `test_pir.cpp` - PIR Motion Sensor
- `test_sound.cpp` - KY-038 Sound Sensor
- `test_buttons.cpp` - Push Buttons (both)
- `test_buzzer.cpp` - Buzzer
- `test_relay.cpp` - Relay & DC Motor
- `test_eink.cpp` - E-Ink Display

## 🔧 How to Run Each Test

### Step 1: Move Test File to src/

Each test needs to be the main program. Use your second TTGO board for testing.

```bash
# Example: Test DHT22
cd /Users/davidcarciente/Documents/PlatformIO/Projects/SOEN422_FinalProject

# Backup current main.cpp
mv src/main.cpp src/main.cpp.fullapp

# Copy test file
cp test/test_dht22.cpp src/main.cpp
```

### Step 2: Upload and Monitor

```bash
pio run --target upload
pio device monitor
```

Or in VS Code:
1. Click PlatformIO icon
2. Click "Upload"
3. Click "Monitor"

### Step 3: Test the Component

Follow the on-screen instructions. Each test will:
- Show you the exact wiring needed
- Display real-time readings
- Tell you if it's working or not

### Step 4: Move to Next Component

When done testing one component:

```bash
# Test next component (example: PIR)
cp test/test_pir.cpp src/main.cpp
pio run --target upload
pio device monitor
```

### Step 5: Restore Full Application

When all tests pass:

```bash
mv src/main.cpp.fullapp src/main.cpp
pio run --target upload
```

---

## 📋 Testing Order (Recommended)

Test in this order (easiest to hardest):

### 1. ✅ Buzzer Test
**File:** `test_buzzer.cpp`  
**Wiring:** GPIO 2 + 100Ω resistor  
**What to expect:** Hear musical scale (8 notes)  
**Pass criteria:** You hear tones clearly

### 2. ✅ DHT22 Test
**File:** `test_dht22.cpp`  
**Wiring:** GPIO 22 + 4.7kΩ pullup  
**What to expect:** Temperature and humidity readings every 2 seconds  
**Pass criteria:** Values look reasonable (not NaN)

### 3. ✅ PIR Motion Test
**File:** `test_pir.cpp`  
**Wiring:** GPIO 25  
**What to expect:** Detects motion when you wave  
**Pass criteria:** Motion count increases when you wave

### 4. ✅ Sound Sensor Test
**File:** `test_sound.cpp`  
**Wiring:** GPIO 36 (AO pin of KY-038)  
**What to expect:** Sound level bars change when you clap/talk  
**Pass criteria:** Values increase with noise

### 5. ✅ Button Test
**File:** `test_buttons.cpp`  
**Wiring:** GPIO 34 & 39 (NEEDS 10kΩ pullups!)  
**What to expect:** Press count increases for each button  
**Pass criteria:** Both buttons register presses  
**Important:** Initial state should show HIGH for both pins

### 6. ✅ Relay & Motor Test
**File:** `test_relay.cpp`  
**Wiring:** GPIO 0 (control), motor in screw terminals  
**What to expect:** Relay clicks, motor spins ON/OFF  
**Pass criteria:** Hear click, motor spins  
**Warning:** Don't hold BOOT button during power-on!

### 7. ✅ E-Ink Display Test
**File:** `test_eink.cpp`  
**Wiring:** 9 pins (13,4,14,15,12,35 + VCC,GND)  
**What to expect:** Test pattern with black and red text/shapes  
**Pass criteria:** Display updates every 10 seconds  
**Note:** Takes ~15 seconds per refresh

---

## 🎯 Component-by-Component Checklist

### DHT22 (GPIO 22)
- [ ] VCC → 3.3V
- [ ] DATA → GPIO 22
- [ ] 4.7kΩ resistor between DATA and 3.3V
- [ ] GND → GND
- [ ] Test shows valid temperature (15-35°C typical)
- [ ] Test shows valid humidity (20-80% typical)

### PIR (GPIO 25)
- [ ] VCC → 5V or 3.3V
- [ ] OUT → GPIO 25
- [ ] GND → GND
- [ ] Test detects motion when you wave
- [ ] Motion count increases

### KY-038 Sound (GPIO 36)
- [ ] + → 5V or 3.3V
- [ ] G → GND
- [ ] AO → GPIO 36
- [ ] DO → Not connected
- [ ] Test shows changing sound levels
- [ ] Bars increase when you clap/talk

### Button GOOD (GPIO 34)
- [ ] One side → GPIO 34
- [ ] Other side → GND
- [ ] 10kΩ resistor between GPIO 34 and 3.3V
- [ ] Initial state reads HIGH (3.3V)
- [ ] Test shows press count increasing

### Button BAD (GPIO 39)
- [ ] One side → GPIO 39
- [ ] Other side → GND
- [ ] 10kΩ resistor between GPIO 39 and 3.3V
- [ ] Initial state reads HIGH (3.3V)
- [ ] Test shows press count increasing

### Buzzer (GPIO 2)
- [ ] + → GPIO 2 through 100Ω resistor
- [ ] - → GND
- [ ] Test plays 8 musical notes
- [ ] You can hear tones clearly

### Relay & Motor (GPIO 0)
- [ ] Relay VCC → 5V
- [ ] Relay GND → GND
- [ ] Relay IN → GPIO 0
- [ ] Motor RED → COM terminal
- [ ] External Power + → NO terminal
- [ ] Motor BLACK → External Power -
- [ ] Test shows relay clicking
- [ ] Motor spins when ON
- [ ] Motor stops when OFF

### E-Ink Display (Multiple GPIOs)
- [ ] VCC → 3.3V
- [ ] GND → GND
- [ ] MOSI → GPIO 13
- [ ] SCK → GPIO 4
- [ ] DC → GPIO 14
- [ ] CS → GPIO 15
- [ ] RST → GPIO 12
- [ ] BUSY → GPIO 35
- [ ] Test shows pattern on display
- [ ] Both black and red colors visible
- [ ] Text is readable

---

## 🔍 Common Issues

### DHT22 Returns NaN
- Missing or wrong value pullup resistor (needs 4.7kΩ)
- Wrong pin (should be GPIO 22)
- Bad DHT22 sensor
- Not enough power

### PIR Doesn't Detect
- PIR needs 30-60 seconds to stabilize after power-on
- Sensitivity potentiometer needs adjustment
- Wrong pin (should be GPIO 25)
- Not enough power

### Sound Sensor Doesn't Change
- Sensitivity potentiometer needs adjustment
- Using DO instead of AO pin
- Try powering with 5V instead of 3.3V
- Wrong pin (should be GPIO 36)

### Buttons Don't Work
- **Most common:** Missing 10kΩ pullup resistors!
- Check initial state shows HIGH (3.3V)
- Wrong GPIO (34 for GOOD, 39 for BAD)
- Button wired backwards

### Relay Doesn't Click
- Not enough power (needs 5V)
- Wrong pin (should be GPIO 0)
- Relay module defective

### Motor Doesn't Spin (Relay Clicks)
- Motor not in COM terminal
- External power not in NO terminal
- External power supply not ON
- Motor BLACK not to external power -

### E-Ink Display Blank
- One or more of 9 connections loose
- Wrong pins (check all 9 carefully)
- Not enough power
- Wait full 15 seconds for refresh

---

## 💡 Testing Tips

1. **Test one at a time** - Don't connect everything at once
2. **Use second TTGO** - Keep your main setup intact
3. **Check serial output** - Set baud to 115200
4. **Take photos** - Document your working wiring
5. **Mark wires** - Use colored wires or labels
6. **Test twice** - Run each test multiple times
7. **Write down results** - Note which components work

## ✅ When All Tests Pass

Once every individual test works on your second TTGO:
1. Transfer the wiring to your main board **one component at a time**
2. Re-test after adding each component
3. This way you'll know immediately if something goes wrong

Good luck with your testing! 🎉
