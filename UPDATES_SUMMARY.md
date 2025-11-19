# Door Node Updates Summary

## Issues Fixed

### 1. Display Mode Switching Loop
**Problem:** Display kept switching between STATUS and PASSWORD modes continuously.

**Root Cause:** Periodic display update was running regardless of current mode, causing PASSWORD mode to be rendered even after auto-hide switched to STATUS mode.

**Solution:** Modified periodic update to only run in STATUS mode:
```cpp
if (displayMode == MODE_STATUS && now - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL)
```

---

## New Features Added

### 2. WiFi Station Mode (Connect to Existing Network)
**What Changed:** Previously only AP mode. Now tries Station mode first, falls back to AP.

**Configuration in `DoorNode.h`:**
```cpp
#define WIFI_STATION_SSID "YourNetworkSSID"     // Your WiFi network name
#define WIFI_STATION_PASSWORD "YourPassword"    // Your WiFi password
#define WIFI_SSID "DoorNode_H967"               // Fallback AP mode
#define WIFI_PASSWORD "admin123"                // Fallback AP password
```

**How it Works:**
1. Tries to connect to your WiFi network (10 second timeout)
2. If successful: Web server accessible at device's local IP
3. If fails: Starts AP mode at 192.168.4.1 (old behavior)

**To Use:** Edit the SSID and password in `include/DoorNode.h` before uploading.

---

### 3. R503 WAKEUP Pin Interrupt (Instant Fingerprint Detection)
**What Changed:** No more polling! Now uses hardware interrupt for instant detection.

**New Pin Assignment:**
- **GPIO 34** → R503 Pin 5 (WAKEUP/Touch_Out)
- This is the blue wire mentioned in wiring guides

**How it Works:**
1. R503 WAKEUP pin goes HIGH when finger touches sensor
2. ESP32 GPIO 34 interrupt fires immediately
3. Fingerprint authentication starts within milliseconds
4. No polling delay, no blocking main loop

**Wiring:**
```
R503 Pin 5 (Blue wire, WAKEUP) → TTGO GPIO 34
```

**Benefits:**
- ⚡ Instant response (no 100ms polling delay)
- 🔋 Lower power consumption (no continuous checking)
- ⚙️ Non-blocking (main loop and web server always responsive)

---

### 4. Breathing Blue LED (Idle State)
**What Changed:** R503 LED now breathes blue when idle/ready.

**LED States:**
- 🔵 **Breathing Blue** - Ready, waiting for finger
- 🟣 **Flashing Purple** - Scanning/authenticating
- 🟣 **Solid Purple** - Match successful
- 🔴 **Flashing Red** - No match or error

**Implementation:**
```cpp
finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
```

Set during initialization and after each authentication completes.

---

## Wiring Update Required

### Connect R503 WAKEUP Pin

**Previous Setup:** Pin 5 (WAKEUP) was not connected.

**New Setup:** Connect the blue wire to GPIO 34.

```
┌─────────────────────────────────────┐
│        R503 Fingerprint Sensor      │
│  ┌─────┐                            │
│  │ 1-8 │  8-Pin Connector           │
│  └─────┘                            │
│                                     │
│  Pin 5: WAKEUP (Touch_Out) ────────┼─── Blue Wire ───→ TTGO GPIO 34
│         Goes HIGH when finger       │
│         detected on sensor          │
└─────────────────────────────────────┘

TTGO Board:
  GPIO 34 (Input-only) ← Blue wire from R503 Pin 5
```

**Note:** GPIO 34 is input-only, perfect for this application since WAKEUP is an output from R503.

---

## Configuration Checklist

Before uploading:

1. ✅ **Edit WiFi credentials** in `include/DoorNode.h`:
   - Change `WIFI_STATION_SSID` to your network name
   - Change `WIFI_STATION_PASSWORD` to your password

2. ✅ **Connect WAKEUP wire**:
   - Blue wire from R503 Pin 5 → TTGO GPIO 34
   - Required for instant fingerprint detection

3. ✅ **Upload firmware**:
   ```bash
   platformio run --target upload
   ```

4. ✅ **Check Serial Monitor** for:
   - WiFi connection status (Station or AP mode)
   - IP address for web portal
   - "Fingerprint WAKEUP interrupt configured"
   - "LED breathing blue (ready)"

---

## Testing

### Test WiFi Station Mode:
1. Open Serial Monitor
2. Look for: `"✓ Connected to WiFi network!"`
3. Note the IP address
4. Access web portal at `http://<IP_ADDRESS>`

### Test Fingerprint WAKEUP:
1. Watch Serial Monitor
2. Touch sensor with finger
3. Should see: `"👆 WAKEUP: Finger detected on sensor!"`
4. LED should change from breathing blue to flashing purple
5. On match: Password displays on e-ink
6. LED returns to breathing blue

### Test LED States:
- Idle: Breathing blue (slow pulse)
- Scanning: Flashing purple (fast blink)
- Success: Solid purple for 1.5s → back to breathing blue
- Failure: Flashing red for 2s → back to breathing blue

---

## Troubleshooting

### WiFi doesn't connect to station:
- Check SSID and password in `DoorNode.h`
- Device will fall back to AP mode (192.168.4.1)
- Serial shows: `"⚠ Station mode failed, starting AP mode..."`

### Fingerprint doesn't trigger:
- Verify blue wire connected: R503 Pin 5 → GPIO 34
- Check Serial for: `"✓ Fingerprint WAKEUP interrupt configured"`
- Test by touching sensor - Serial should show WAKEUP message

### LED stays off or wrong color:
- Check R503 power (3.3V/5V depending on sensor model)
- Verify sensor initialized: Serial shows `"✓ R503 fingerprint sensor found!"`
- LED should start breathing blue after initialization

---

## Summary of Changes

| Component | Before | After |
|-----------|--------|-------|
| **Display Update** | Periodic update always runs | Only updates in STATUS mode |
| **WiFi Mode** | AP only (192.168.4.1) | Station first, AP fallback |
| **Fingerprint Detection** | 100ms polling | Hardware interrupt (instant) |
| **R503 LED** | Off when idle | Breathing blue when ready |
| **GPIO 34** | Not used | WAKEUP interrupt input |

All changes maintain backward compatibility - if Station mode fails, AP mode works as before. If WAKEUP isn't connected (no wire), the interrupt simply won't fire (harmless).
