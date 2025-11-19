# E-Ink Display Setup Guide

## Hardware Information
- **Display:** EK79686 2.7" Tri-Color E-Paper Display (264x176)
- **Board:** TTGO LoRa32 V1 (ESP32)
- **Colors:** Black, Red, White
- **Refresh Time:** ~15 seconds per update

## Pin Connections

| Display Pin | TTGO GPIO | Description |
|-------------|-----------|-------------|
| **ECS** (CS) | GPIO 15 | E-ink Chip Select |
| **D/C** | GPIO 14 | Data/Command |
| **RST** | GPIO 12 | Reset |
| **BUSY** | GPIO 35 | Busy Signal (input-only OK) |
| **MOSI** | GPIO 13 | SPI Data Out |
| **SCK** | GPIO 4 | SPI Clock |
| **VCC** | 3.3V | Power |
| **GND** | GND | Ground |
| **SRCS** | N/C | Not Connected (SRAM disabled) |

## PlatformIO Configuration

### platformio.ini
```ini
[env:ttgo-lora32-v1]
platform = espressif32
board = ttgo-lora32-v1
framework = arduino
monitor_speed = 115200
lib_deps = 
	adafruit/Adafruit GFX Library@^1.12.4
	adafruit/Adafruit EPD@^4.5.4
	adafruit/Adafruit BusIO@^1.16.1
```

## Quick Start

1. **Copy the template:**
   - Use `src/main_eink_template.cpp` as a starting point
   - Copy it to `main.cpp` or rename when ready to use

2. **Verify pin connections match your wiring**

3. **Build and upload:**
   ```bash
   pio run --target upload
   ```

4. **Monitor output:**
   ```bash
   pio device monitor
   ```

## Code Structure

```cpp
#include "Adafruit_ThinkInk.h"

// Pin definitions
#define EPD_MOSI 13
#define EPD_SCK 4
#define EPD_DC 14
#define EPD_CS 15
#define EPD_RESET 12
#define EPD_BUSY 35
#define SRAM_CS -1

// Create display object
ThinkInk_270_Tricolor_Z70 display(EPD_MOSI, EPD_SCK, EPD_DC, EPD_RESET, EPD_CS, SRAM_CS, EPD_BUSY);

void setup() {
  display.begin(THINKINK_TRICOLOR);
  display.clearBuffer();
  
  // Your drawing code here
  display.fillRect(10, 10, 50, 50, EPD_BLACK);
  
  display.display();  // Update screen
}

void loop() {
  // E-ink is static, no need for constant updates
}
```

## Available Drawing Functions

### Colors
- `EPD_BLACK` - Black
- `EPD_RED` - Red/accent color  
- `EPD_WHITE` - White/background

### Shapes
```cpp
display.drawPixel(x, y, color);
display.drawLine(x0, y0, x1, y1, color);
display.drawRect(x, y, width, height, color);
display.fillRect(x, y, width, height, color);
display.drawCircle(x, y, radius, color);
display.fillCircle(x, y, radius, color);
display.drawTriangle(x0, y0, x1, y1, x2, y2, color);
display.fillTriangle(x0, y0, x1, y1, x2, y2, color);
```

### Text
```cpp
display.setTextColor(EPD_BLACK);
display.setTextSize(2);
display.setCursor(x, y);
display.print("Hello");
display.println("World");
```

### Screen Control
```cpp
display.clearBuffer();      // Clear to white
display.fillScreen(color);  // Fill entire screen
display.display();          // Update display (takes ~15s)
```

## Important Notes

⚠️ **Display Longevity:**
- Don't update more than once every **3 minutes** (180 seconds)
- E-ink displays degrade with frequent updates
- Perfect for static/slow-changing content

⏱️ **Refresh Time:**
- Full refresh takes ~15 seconds
- Be patient - this is normal for e-ink!
- Display will flicker during refresh

🔋 **Power:**
- Display only uses power during refresh
- Static images consume no power
- Great for battery-powered projects

📐 **Display Size:**
- Width: 264 pixels
- Height: 176 pixels
- Origin (0,0) is top-left corner

🔌 **SRAM Chip:**
- Not required (set to -1 in code)
- SRCS pin can be left unconnected
- Only needed for faster partial updates

## Troubleshooting

### Display not updating
- Check all 8 wire connections (especially VCC and GND)
- Verify pin numbers match your wiring
- Ensure 3.3V power supply is sufficient

### GPIO errors
- GPIO 34 and 35 are **input-only** on ESP32
- Can only be used for BUSY pin (not CS, DC, RST, MOSI, or SCK)

### Compilation errors
- Verify libraries are installed in platformio.ini
- Run `pio lib install` to update dependencies

### Busy timeout errors
- Can disable BUSY pin (set to -1) if needed
- Display will use fixed delays instead

## Resources

- [Adafruit EPD Library](https://github.com/adafruit/Adafruit_EPD)
- [Adafruit GFX Graphics Library](https://learn.adafruit.com/adafruit-gfx-graphics-library)
- [E-Ink Display Guide](https://learn.adafruit.com/adafruit-2-7-eink-display-breakouts-and-shields)

---
**Template Created:** November 15, 2025  
**Board:** TTGO LoRa32 V1  
**Display:** EK79686 2.7" Tri-Color
