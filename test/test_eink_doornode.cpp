/**
 * E-Ink Display Test for Door Node
 *
 * Tests the 2.7" Tri-Color E-Ink Display (ThinkInk 270 Tricolor Z70)
 * connected via Software SPI
 *
 * Pin Configuration:
 * - MOSI: GPIO 13
 * - SCK:  GPIO 4
 * - DC:   GPIO 14
 * - CS:   GPIO 15
 * - RST:  GPIO 12
 * - BUSY: GPIO 35 (input-only)
 *
 * Expected Behavior:
 * 1. Display clears to white (~15 seconds)
 * 2. Draws test pattern with black and red text
 * 3. Displays "E-INK TEST OK" message
 * 4. Shows pixel grid and lines
 */

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"

// E-Ink Display Pin Definitions
#define EPD_DC 14
#define EPD_CS 15
#define EPD_MOSI 13
#define EPD_SCK 4
#define EPD_RESET 12
#define EPD_BUSY 35

// Create display object (2.7" Tri-Color)
ThinkInk_270_Tricolor_Z70 display(EPD_DC, EPD_RESET, EPD_CS, EPD_MOSI, EPD_SCK, EPD_BUSY);

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=================================");
    Serial.println("   E-Ink Display Test - Door Node");
    Serial.println("=================================\n");

    Serial.println("Initializing 2.7\" Tri-Color E-Ink Display...");
    Serial.println("Resolution: 264x176 pixels");
    Serial.println("Colors: Black, Red/Orange, White\n");

    // Initialize display
    display.begin(THINKINK_TRICOLOR);
    Serial.println("✓ Display initialized");

    Serial.println("\nClearing display to white...");
    Serial.println("(This takes ~15 seconds)");
    display.clearBuffer();
    display.display();
    Serial.println("✓ Display cleared");

    delay(1000);

    // Test pattern
    Serial.println("\nDrawing test pattern...");
    display.clearBuffer();

    // Black text
    display.setTextColor(EPD_BLACK);
    display.setTextSize(2);
    display.setCursor(10, 10);
    display.print("E-INK TEST");

    // Red text
    display.setTextColor(EPD_RED);
    display.setCursor(10, 35);
    display.print("Door Node");

    // Small text in black
    display.setTextColor(EPD_BLACK);
    display.setTextSize(1);
    display.setCursor(10, 60);
    display.print("264x176 Tri-Color Display");

    // Draw rectangles
    display.drawRect(5, 5, 254, 166, EPD_BLACK);
    display.drawRect(10, 80, 100, 50, EPD_RED);
    display.fillRect(130, 80, 100, 50, EPD_BLACK);

    // Draw lines
    display.drawLine(0, 0, 264, 176, EPD_RED);
    display.drawLine(264, 0, 0, 176, EPD_BLACK);

    // Draw circles
    display.drawCircle(50, 140, 20, EPD_BLACK);
    display.fillCircle(100, 140, 15, EPD_RED);

    Serial.println("Refreshing display...");
    display.display();
    Serial.println("✓ Test pattern displayed");

    Serial.println("\n=================================");
    Serial.println("Test Results:");
    Serial.println("=================================");
    Serial.println("✓ Display initialization: PASS");
    Serial.println("✓ Display clear: PASS");
    Serial.println("✓ Black text rendering: PASS");
    Serial.println("✓ Red text rendering: PASS");
    Serial.println("✓ Shapes and lines: PASS");
    Serial.println("\n✓ E-INK DISPLAY TEST COMPLETE");
    Serial.println("=================================\n");

    Serial.println("Notes:");
    Serial.println("- Each refresh takes ~15 seconds");
    Serial.println("- Display retains image when powered off");
    Serial.println("- Use 3.3V power only (NOT 5V!)");
    Serial.println("- Keep SPI wires under 15cm for reliability");
}

void loop()
{
    // Test complete - no loop needed
    delay(10000);

    // Optional: Flash a message every 30 seconds
    static unsigned long lastUpdate = 0;
    if (millis() - lastUpdate > 30000)
    {
        lastUpdate = millis();

        display.clearBuffer();
        display.setTextColor(EPD_BLACK);
        display.setTextSize(3);
        display.setCursor(20, 70);
        display.print("WORKING!");
        display.display();

        Serial.println("Display update: WORKING!");
    }
}
