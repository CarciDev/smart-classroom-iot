# Quick Reference Guide - Refactored DoorNode

## 📁 File Locations

### Core Files
- `include/DoorNode_New.h` - Main header
- `src/DoorNode_New.cpp` - Main orchestrator (280 lines)
- `src/DoorNode.cpp.original` - Original backup (1,400 lines)

### Module Directories
```
src/DoorNode/
├── Auth/           Fingerprint authentication
├── Core/           LoRa communication
├── Display/        All display rendering
├── Hardware/       GPIO and interrupts
├── Schedule/       Schedule and state management
├── Utils/          Helper utilities
└── Web/            Web server and authentication
```

## 🔧 Common Tasks

### Adding a New Feature

**Example: Add new display mode**
1. Create `src/DoorNode/Display/NewModeDisplay.h`
2. Create `src/DoorNode/Display/NewModeDisplay.cpp`
3. Add to `DisplayRenderer::render()` switch statement
4. No changes needed to other modules!

### Modifying Hardware Pins

Edit: `src/DoorNode/Hardware/HardwareManager.h`
```cpp
#define STATUS_LED_PIN 2    // Change pin here
```
All modules automatically use new pin.

### Adding Web Route

Edit: `src/DoorNode/Web/WebServerManager.cpp`
```cpp
void WebServerManager::initWebServer() {
    server->on("/newroute", HTTP_GET, [this]() { handleNewRoute(); });
}
```

### Changing Display Update Interval

Edit: `include/DoorNode_New.h`
```cpp
#define DISPLAY_UPDATE_INTERVAL 45000  // milliseconds
```

## 🎯 Key Functions

### Main Update Loop
**Location:** `src/DoorNode_New.cpp::update()`
**Purpose:** Coordinates all modules
**Called from:** `main_door_node.cpp` loop()

### Fingerprint Check
**Location:** `src/DoorNode/Auth/FingerprintAuth.cpp::checkFingerprint()`
**Purpose:** Non-blocking fingerprint scanning
**Called from:** DoorNode::update()

### Display Update
**Location:** `src/DoorNode_New.cpp::updateDisplay()`
**Purpose:** Renders current mode to e-ink
**Delegates to:** DisplayRenderer

### State Determination
**Location:** `src/DoorNode/Schedule/StateManager.cpp::determineRoomState()`
**Purpose:** Calculates room state from all inputs
**Returns:** RoomState enum

## 🔍 Finding Code

### "Where is the PIN display logic?"
→ `src/DoorNode/Display/PasswordDisplay.cpp`

### "Where is fingerprint enrollment?"
→ `src/DoorNode/Auth/FingerprintAuth.cpp::enrollFingerprint()`

### "Where are GPIO pins configured?"
→ `src/DoorNode/Hardware/HardwareManager.cpp::begin()`

### "Where is the web login handled?"
→ `src/DoorNode/Web/WebServerManager.cpp::handleLogin()`

### "Where is comfort score calculated?"
→ `src/DoorNode/Utils/ComfortCalculator.cpp::getComfortLevel()`

### "Where is the next class determined?"
→ `src/DoorNode/Schedule/ScheduleManager.cpp::getNextClass()`

## 🐛 Debugging

### Display not updating?
Check: `DisplayRenderer.cpp::render()` - add Serial.println()

### Fingerprint not working?
Check: `FingerprintAuth.cpp::begin()` - verify sensor connection

### Web server not accessible?
Check: `WebServerManager.cpp::initWiFi()` - check WiFi credentials

### LED not changing?
Check: `StateManager.cpp::updateStatusLED()` - verify Nano connection

## 📊 Memory Usage

```
RAM:   46,320 bytes / 327,680 bytes (14.1%)
Flash: 844,073 bytes / 1,310,720 bytes (64.4%)
```

## 🔨 Build Commands

### Compile
```bash
platformio run -e door-node
```

### Upload
```bash
platformio run -e door-node --target upload
```

### Monitor
```bash
platformio device monitor -e door-node
```

### Clean Build
```bash
platformio run -e door-node --target clean
platformio run -e door-node
```

## 📝 Module Responsibilities

| Module | Does | Doesn't Do |
|--------|------|------------|
| HardwareManager | GPIO, interrupts | Business logic |
| DisplayRenderer | Coordinate display | Render details |
| PasswordDisplay | Render PIN screen | Manage timeout |
| StatusDisplay | Render status screen | Fetch data |
| FingerprintAuth | R503 operations | Display updates |
| WebServerManager | HTTP server | Authentication logic |
| AuthMiddleware | Session tokens | HTTP routing |
| ScheduleManager | Schedule queries | Time keeping (uses Nano) |
| StateManager | State determination | Sensor reading |
| ComfortCalculator | Score calculations | Data collection |

## 🎓 Design Principles Used

### Single Responsibility
Each module has ONE clear purpose

### Dependency Injection
Hardware objects passed as pointers
```cpp
DisplayRenderer* displayRenderer = new DisplayRenderer();
PasswordDisplay* passwordDisplay = new PasswordDisplay(displayRenderer->getDisplay());
```

### Separation of Concerns
Display logic ≠ Business logic ≠ Hardware control

### DRY (Don't Repeat Yourself)
Common functions in Utils (DisplayUtils, ComfortCalculator)

### Open/Closed Principle
Easy to extend (add modules) without modifying existing code

## ⚠️ Important Notes

### Include Paths
All modules use relative paths:
```cpp
#include "../Utils/DisplayUtils.h"  // From Display/ to Utils/
```

### Static Members
HardwareManager uses static members for ISRs:
```cpp
static volatile bool buttonPressed;
static void IRAM_ATTR buttonISR();
```

### Callback Pattern
FingerprintAuth uses callback for async results:
```cpp
void setAuthCallback(void (*callback)(bool, uint8_t, uint8_t));
```

### Shared Resources
Never create duplicate Display/Nano/Fingerprint objects!
Always pass existing pointers.

## 🚀 Next Steps After Testing

1. ✅ Confirm hardware works with new code
2. Replace original: `mv DoorNode_New.cpp DoorNode.cpp`
3. Update header: `mv DoorNode_New.h DoorNode.h`
4. Update platformio.ini: Use `DoorNode.cpp` instead of `DoorNode_New.cpp`
5. Delete backup once stable

## 📞 Support

### Compilation Errors?
- Check include paths (relative from module location)
- Verify all modules in `src/DoorNode/` are included
- Check platformio.ini has `+<DoorNode/**/*.cpp>`

### Runtime Errors?
- Add Serial.println() in each module's key functions
- Check hardware connections (pins, wiring)
- Verify Nano communication (test with ping)

### Memory Issues?
- Review shared pointers (no duplication)
- Check for memory leaks (delete in destructors)
- Use static methods where possible

---

**Quick Start:** Upload code → Test display → Test fingerprint → Test web server → Verify all features
