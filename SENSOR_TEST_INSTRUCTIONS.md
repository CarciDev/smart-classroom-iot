# Sensor Testing Instructions

## 🧪 How to Run the Sensor Test

The `sensor_test.cpp` file tests each component individually to verify your wiring before running the full weather station.

### Step 1: Temporarily Rename Main File

PlatformIO can only compile one file with `setup()` and `loop()` at a time.

```bash
cd src
mv main.cpp main.cpp.backup
mv sensor_test.cpp main.cpp
```

### Step 2: Upload Test Program

```bash
pio run --target upload
pio device monitor
```

Or in VS Code:
1. Click the PlatformIO icon in sidebar
2. Click "Upload" under your project
3. Click "Monitor" to open serial monitor

### Step 3: Run Through All Tests

The test program will automatically run 7 tests in sequence:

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
- **Fail**: Check wiring per troubleshooting section

### Step 4: Review Results

After all tests complete, you'll see a summary. Look for any `✗ FAIL` results and follow the troubleshooting tips provided.

### Step 5: Fix Issues and Retest

If any tests fail:
1. Review the troubleshooting section for that test
2. Check your wiring against the WIRING_GUIDE.md
3. Press the RESET button on TTGO to run tests again

### Step 6: Restore Main Program

Once all tests pass:

```bash
cd src
mv main.cpp sensor_test.cpp.backup
mv main.cpp.backup main.cpp
```

Then upload the main weather station program:

```bash
pio run --target upload
```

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

---

## ⚠️ Important Notes

1. **E-Ink Display Not Tested**: The display refresh takes ~15 seconds, too slow for quick testing. It will be tested in the main program.

2. **LoRa Not Tested**: LoRa transmission requires proper antenna and takes time. Test it in the main program.

3. **Tests Repeat**: After completing all tests, the program waits 30 seconds and repeats. Press RESET to run immediately again.

4. **Serial Monitor**: Set baud rate to **115200** in your serial monitor.

5. **Interactive Tests**: Some tests (buzzer, motor) ask for your confirmation. Type 'y' or 'n', or just wait 5 seconds to auto-pass.

---

## 🎯 Success Criteria

All tests should show `✓ PASS`. If you see any `✗ FAIL`:
- Follow the troubleshooting section in the test output
- Check WIRING_GUIDE.md for correct connections
- Verify resistor values (4.7kΩ for DHT22, 10kΩ for buttons, 100Ω for buzzer)
- Test components with multimeter if available

Once all sensors pass, you're ready to run the full weather station! 🎉
