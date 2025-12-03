# Component Testing Guide

Complete guide for testing individual components and running comprehensive sensor tests on your TTGO LoRa32 board.

## 📁 Test Files Location

All test files are in the `test/` folder:
- `test_dht22.cpp` - DHT22 Temperature/Humidity
- `test_pir.cpp` - PIR Motion Sensor
- `test_sound.cpp` - KY-038 Sound Sensor
- `test_buttons.cpp` - Push Buttons (both)
- `test_buzzer.cpp` - Buzzer
- `test_relay.cpp` - Relay & DC Motor
- `test_eink.cpp` - E-Ink Display
- Additional component-specific tests

---

## 🔧 How to Run Individual Tests

### Method 1: Copy Test File to src/

```bash
# Example: Test DHT22
cd /Users/davidcarciente/Documents/PlatformIO/Projects/SOEN422_FinalProject

# Backup current main.cpp
mv src/main.cpp src/main.cpp.fullapp

# Copy test file
cp test/test_dht22.cpp src/main.cpp
```

### Method 2: Upload and Monitor

```bash
pio run --target upload
pio device monitor
```

Or in VS Code:
1. Click PlatformIO icon
2. Click "Upload"
3. Click "Monitor"

### Method 3: Restore Full Application

When done testing:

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
**Expected:** Temperature 15-35°C, Humidity 20-80%

### 3. ✅ PIR Motion Test
**File:** `test_pir.cpp`  
**Wiring:** GPIO 25  
**What to expect:** Detects motion when you wave  
**Pass criteria:** Motion count increases when you wave  
**Note:** Wait 30-60 seconds after power-on for PIR to stabilize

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

## 🧪 Comprehensive Sensor Test

The `sensor_test.cpp` file tests each component sequentially in a single test run.

### Step 1: Prepare Test Program

```bash
cd src
mv main.cpp main.cpp.backup
mv sensor_test.cpp main.cpp
```

### Step 2: Upload and Monitor

```bash
pio run --target upload
pio device monitor
```

### Step 3: Run Through All Tests

The test program automatically runs 7 tests:

#### Test 1: Power Rails ⚡
- Verifies board is powered and ADC working
- **Expected**: All checks pass

#### Test 2: DHT22 Temperature/Humidity 🌡️
- **Action**: Wait 2 seconds for reading
- **Expected**: Temperature 15-35°C, Humidity 20-80%
- **Pass**: Beep sound
- **Fail**: Check 4.7kΩ pullup resistor on GPIO 22

#### Test 3: PIR Motion Sensor 👋
- **Action**: Wave your hand in front of PIR for 10 seconds
- **Expected**: Multiple motion detections with beeps
- **Pass**: Double beep
- **Fail**: Check VCC→5V, OUT→GPIO 25, GND→GND

#### Test 4: KY-038 Sound Sensor 👏
- **Action**: Clap hands or talk loudly for 5 seconds
- **Expected**: Sound level bars change with noise
- **Pass**: Beep sound
- **Fail**: Check +→5V, G→GND, AO→GPIO 36, adjust potentiometer

#### Test 5: Push Buttons 🔘
- **Action**: Press both GOOD and BAD buttons within 10 seconds
- **Expected**: Each button press triggers beep and confirmation
- **Pass**: Double beep
- **Fail**: Check 10kΩ pullup resistors on GPIO 34 and 39

#### Test 6: Buzzer 🔊
- **Action**: Listen for 3 different tones
- **Expected**: You hear low, medium, and high pitched beeps
- **Response**: Type 'y' for yes or 'n' for no (or wait 5 seconds for auto-pass)
- **Fail**: Check buzzer +→GPIO 2 (through 100Ω), -→GND

#### Test 7: Relay & DC Motor ⚙️
- **Action**: Watch/listen for 2 cycles of ON (3s) / OFF (2s)
- **Expected**: 
  - Relay clicks audibly
  - Motor spins when relay is ON
  - Motor stops when relay is OFF
- **Response**: Type 'y' or 'n' (or wait for auto-pass)

### Step 4: Review Results

After all tests complete, you'll see a summary. Look for any `✗ FAIL` results.

### Step 5: Fix Issues and Retest

If any tests fail:
1. Review the troubleshooting section
2. Check your wiring against WIRING_GUIDE.md
3. Press RESET button to run tests again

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

## 🔧 Quick Troubleshooting

### DHT22 Read Failed
- **Check**: 4.7kΩ resistor between GPIO 22 and 3.3V
- **Check**: VCC→3.3V, DATA→GPIO 22, GND→GND
- **Try**: Different DHT22 sensor

### PIR Not Detecting
- **Wait**: 30-60 seconds after power-on for PIR to stabilize
- **Adjust**: Sensitivity potentiometer on HC-SR501
- **Check**: VCC→5V or 3.3V, OUT→GPIO 25

### Sound Sensor Not Responding
- **Adjust**: Sensitivity potentiometer on KY-038
- **Try**: Power with 5V instead of 3.3V
- **Check**: +→5V, G→GND, AO→GPIO 36

### Buttons Don't Work
- **Critical**: Must have 10kΩ pullup resistors to 3.3V
- **Check**: One side→GPIO 34/39, other side→GND
- **Test**: Multimeter should read 3.3V unpressed, 0V pressed

### Motor Doesn't Spin
- **Listen**: Does relay click?
  - **No click**: Check VCC→5V, IN→GPIO 0
  - **Clicks but no spin**: Check motor RED→COM, Power+→NO, BLACK→Power-
- **Check**: External power supply is ON and correct voltage
- **Test**: Connect motor directly to power supply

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

---

## ⚠️ Important Notes

1. **E-Ink Display Not Tested in Quick Tests**: The display refresh takes ~15 seconds, too slow for quick testing. It will be tested in the main program or separate display test.

2. **LoRa Not Tested**: LoRa transmission requires proper antenna and takes time. Test it in the main program.

3. **Tests Repeat**: After completing all tests, the program waits 30 seconds and repeats. Press RESET to run immediately again.

4. **Serial Monitor**: Set baud rate to **115200** in your serial monitor.

5. **Interactive Tests**: Some tests (buzzer, motor) ask for your confirmation. Type 'y' or 'n', or just wait 5 seconds to auto-pass.

---

## ✅ Success Criteria

All tests should show `✓ PASS`. If you see any `✗ FAIL`:
- Follow the troubleshooting section in the test output
- Check WIRING_GUIDE.md for correct connections
- Verify resistor values (4.7kΩ for DHT22, 10kΩ for buttons, 100Ω for buzzer)
- Test components with multimeter if available

Once all sensors pass, you're ready to run the full weather station! 🎉

---

## 📝 Expected Serial Output

```
╔════════════════════════════════════════════════╗
║  TTGO LoRa32 Weather Station - SENSOR TEST    ║
║  Board: v1.6.1 (T3)                           ║
╚════════════════════════════════════════════════╝

This program tests each sensor individually.
Follow the instructions for each test.

Configuring GPIO pins...
✓ GPIO configuration complete

════════════════════════════════════════════════
  Starting sensor tests in 2 seconds...
════════════════════════════════════════════════

════════════════════════════════════════════════
  TEST 1: Power Rails
════════════════════════════════════════════════
  Testing if board is powered and pins are configured...
  Board powered: ✓ PASS
  Serial communication: ✓ PASS
  ADC operational: ✓ PASS

  ✓ Power rails test complete

════════════════════════════════════════════════
  TEST 2: DHT22 Temperature/Humidity Sensor
════════════════════════════════════════════════
  Reading DHT22 sensor (this takes 2 seconds)...
  Pin: GPIO 22
  Expected: Temperature 15-35°C, Humidity 20-80%

  Temperature: 23.5 °C
  Humidity: 55.0 %

  DHT22 temperature reading: ✓ PASS
  DHT22 humidity reading: ✓ PASS

  ✓ DHT22 sensor test complete

[... continues for all 7 tests ...]
```
