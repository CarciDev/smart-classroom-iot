# DoorNode Architecture Diagram

## Layered Architecture

```
┌────────────────────────────────────────────────────────────────┐
│                         DoorNode                               │
│                   (Main Orchestrator)                          │
│                      ~280 lines                                │
│                                                                │
│  Coordinates: Initialization, Update Loop, State Management    │
└────────────────────────────────────────────────────────────────┘
                                 │
         ┌───────────────────────┼───────────────────────┐
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐   ┌──────────────────┐   ┌─────────────────┐
│   Hardware      │   │    Display       │   │      Auth       │
│   Management    │   │   Rendering      │   │  Fingerprint    │
│                 │   │                  │   │                 │
│ • GPIO          │   │ • DisplayRenderer│   │ • R503 Sensor   │
│ • Interrupts    │   │ • PasswordDisplay│   │ • Enrollment    │
│ • Buttons       │   │ • StatusDisplay  │   │ • Continuous    │
│ • Door Sensor   │   │ • QR Generator   │   │   Check         │
└─────────────────┘   └──────────────────┘   └─────────────────┘
         │                       │                       │
         └───────────────────────┼───────────────────────┘
                                 │
         ┌───────────────────────┼───────────────────────┐
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐   ┌──────────────────┐   ┌─────────────────┐
│      Web        │   │   Schedule &     │   │     Utilities   │
│    Server       │   │     State        │   │                 │
│                 │   │                  │   │ • DisplayUtils  │
│ • WiFi          │   │ • ClassSchedule  │   │ • Comfort       │
│ • HTTP Routes   │   │ • StateManager   │   │   Calculator    │
│ • Auth          │   │ • LED Control    │   │ • Packet        │
│ • Handlers      │   │ • Room State     │   │   Validator     │
└─────────────────┘   └──────────────────┘   └─────────────────┘
         │                       │                       │
         └───────────────────────┼───────────────────────┘
                                 │
                                 ▼
                    ┌──────────────────────┐
                    │     Hardware Layer   │
                    │                      │
                    │ • E-Ink Display      │
                    │ • R503 Sensor        │
                    │ • Arduino Nano       │
                    │ • WiFi Radio         │
                    │ • LoRa (optional)    │ ← #ifdef ENABLE_LORA
                    └──────────────────────┘
```

## Data Flow

```
User Action (Fingerprint)
    │
    ▼
┌─────────────────────┐
│ FingerprintAuth     │  ← Non-blocking check in main loop
│ (checks sensor)     │
└─────────────────────┘
    │
    ▼ (Auth callback)
┌─────────────────────┐
│ DoorNode            │  ← Receives authentication result
│ (orchestrator)      │
└─────────────────────┘
    │
    ▼ (Show password)
┌─────────────────────┐
│ DisplayRenderer     │  ← Coordinates display update
└─────────────────────┘
    │
    ▼ (Delegates to)
┌─────────────────────┐
│ PasswordDisplay     │  ← Renders PIN screen
│ + QRCodeGenerator   │  ← Adds QR code
└─────────────────────┘
    │
    ▼
┌─────────────────────┐
│ E-Ink Display       │  ← Physical hardware updates
└─────────────────────┘
```

## Module Dependencies

```
DoorNode (Orchestrator)
    │
    ├─→ HardwareManager (GPIO, Interrupts)
    │
    ├─→ DisplayRenderer
    │   ├─→ PasswordDisplay
    │   │   ├─→ DisplayUtils
    │   │   └─→ QRCodeGenerator
    │   └─→ StatusDisplay
    │       ├─→ DisplayUtils
    │       └─→ QRCodeGenerator
    │
    ├─→ FingerprintAuth
    │   └─→ NanoController (audio feedback)
    │
    ├─→ WebServerManager
    │   └─→ AuthMiddleware
    │
    ├─→ ScheduleManager
    │   └─→ NanoController (RTC time)
    │
    ├─→ StateManager
    │   ├─→ NanoController (RGB LED)
    │   └─→ ScheduleManager
    │
    ├─→ LoRaComm
    │   └─→ PacketValidator
    │
    └─→ ComfortCalculator (static utility)
```

## Shared Resources

```
┌──────────────────────────────────────────────┐
│            Shared Hardware Objects           │
│                                              │
│  • ThinkInk Display    (1 instance)          │
│  • NanoController      (1 instance)          │
│  • Adafruit_Fingerprint (1 instance)         │
│  • WebServer           (1 instance)          │
│                                              │
│  Passed as pointers to modules               │
│  → No duplication, efficient memory          │
└──────────────────────────────────────────────┘
```

## Module Size Distribution

```
Lines of Code per Module:

FingerprintAuth  ████████████████████████████ 268
DisplayRenderer  ███████ 72
PasswordDisplay  ██████ 64
StatusDisplay    ███████████████ 154
QRCodeGenerator  ██████ 60
HardwareManager  ███████ 77
WebServerManager ████████████████ 167
AuthMiddleware   █████ 56
ScheduleManager  ██████████████ 148
StateManager     ██████████ 107
DisplayUtils     ██████ 61
ComfortCalculator █████ 59
PacketValidator  ██ 25
LoRaComm         ███ 37

DoorNode (Main)  ████████████████████████████ 280

Average: ~80 lines per module
Max: 268 lines
Min: 25 lines
```

## Communication Patterns

### Callback Pattern (Fingerprint Auth)
```
FingerprintAuth → callback → DoorNode → showPassword() → DisplayRenderer
```

### Request-Response (Web Server)
```
HTTP Request → WebServerManager → AuthMiddleware → Handler → HTTP Response
```

### State Updates (Room State)
```
LoRa Data → DoorNode → StateManager → determines state → updates LED
```

### Display Updates
```
Timer → DoorNode → prepares RoomData → DisplayRenderer → delegates → renders
```

## Benefits Summary

### Before Refactoring
```
┌────────────────────────────────┐
│        DoorNode.cpp            │
│         1,400 lines            │
│                                │
│  All functionality mixed:      │
│  • Display rendering           │
│  • Authentication              │
│  • Web server                  │
│  • Hardware control            │
│  • State management            │
│  • Schedule logic              │
│  • ... everything else         │
└────────────────────────────────┘
```

### After Refactoring
```
┌─────────────┐ ┌─────────────┐ ┌─────────────┐
│  Hardware   │ │   Display   │ │    Auth     │
│   ~123 L    │ │   ~482 L    │ │   ~329 L    │
└─────────────┘ └─────────────┘ └─────────────┘

┌─────────────┐ ┌─────────────┐ ┌─────────────┐
│     Web     │ │  Schedule   │ │   Utils     │
│   ~329 L    │ │   ~353 L    │ │   ~243 L    │
└─────────────┘ └─────────────┘ └─────────────┘

┌─────────────────────────────────────────────┐
│           DoorNode (Orchestrator)           │
│                  ~280 lines                 │
│  Coordinates all modules, minimal logic     │
└─────────────────────────────────────────────┘
```

## Testing Strategy

```
Unit Tests (per module)
    │
    ├─→ HardwareManager: Mock GPIO, test interrupts
    ├─→ DisplayUtils: Test text centering, formatting
    ├─→ ComfortCalculator: Test score calculations
    ├─→ QRCodeGenerator: Validate QR code generation
    └─→ FingerprintAuth: Mock sensor responses

Integration Tests (module pairs)
    │
    ├─→ DisplayRenderer + StatusDisplay
    ├─→ StateManager + ScheduleManager
    └─→ WebServer + AuthMiddleware

System Tests (full system)
    │
    └─→ DoorNode orchestrator with real hardware
```
