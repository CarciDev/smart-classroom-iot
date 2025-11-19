/**
 * test_eink.cpp
 *
 * Weather Station UI Test for 2.7" E-Ink Display (EK79686 Tri-Color)
 * Displays sample weather station interface
 * Pins: GPIO 13, 4, 14, 15, 12, 35 (Software SPI)
 * WARNING: Display refresh takes ~15 seconds!
 */

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"

// E-Ink Display pins
#define EPD_MOSI 13
#define EPD_SCK 4
#define EPD_DC 14
#define EPD_CS 15
#define EPD_RESET 12
#define EPD_BUSY 35
#define SRAM_CS -1

ThinkInk_270_Tricolor_Z70 display(EPD_MOSI, EPD_SCK, EPD_DC, EPD_RESET,
                                  EPD_CS, SRAM_CS, EPD_BUSY);

// Sample data that will change over time
float temperature = 22.5;
float humidity = 55.0;
uint16_t noiseLevel = 150;
uint8_t motionCount = 3;
uint8_t comfortScore = 85;
bool fanOn = false;
int updateCount = 0;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║  Weather Station E-Ink UI Test        ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Pins (Software SPI):");
    Serial.println("  MOSI → GPIO 13");
    Serial.println("  SCK → GPIO 4");
    Serial.println("  DC → GPIO 14");
    Serial.println("  CS → GPIO 15");
    Serial.println("  RST → GPIO 12");
    Serial.println("  BUSY → GPIO 35");
    Serial.println();
    Serial.println("Wiring:");
    Serial.println("  Display VCC → 3.3V");
    Serial.println("  Display GND → GND");
    Serial.println("  (Connect all 9 pins as shown above)");
    Serial.println();

    Serial.println("Initializing display...");
    display.begin(THINKINK_TRICOLOR);
    Serial.println("✓ Display initialized");
    Serial.println();
    Serial.println("⏳ Drawing Weather Station UI...");
    Serial.println("   (This takes ~15 seconds)");
    Serial.println();
}

void drawWeatherStationUI()
{
    display.clearBuffer();

    // === HEADER ===
    display.setTextColor(EPD_BLACK);
    display.setTextSize(2);
    display.setCursor(5, 5);
    display.println("WEATHER");
    display.setCursor(5, 22);
    display.println("STATION");

    // Divider line
    display.drawFastHLine(0, 42, 264, EPD_BLACK);

    // === COMFORT SCORE (Large, centered) ===
    display.setTextSize(3);
    display.setCursor(95, 50);
    if (comfortScore >= 70)
    {
        display.setTextColor(EPD_BLACK);
    }
    else if (comfortScore >= 50)
    {
        display.setTextColor(EPD_BLACK);
    }
    else
    {
        display.setTextColor(EPD_RED);
    }
    display.print(comfortScore);

    display.setTextSize(1);
    display.setTextColor(EPD_BLACK);
    display.setCursor(85, 75);
    display.println("Comfort Score");

    // === SENSOR DATA (Left Column) ===
    display.setTextSize(1);
    display.setTextColor(EPD_BLACK);

    // Temperature
    display.setCursor(5, 95);
    display.print("Temp: ");
    display.print(temperature, 1);
    display.print("C");

    // Humidity
    display.setCursor(5, 110);
    display.print("Humid: ");
    display.print(humidity, 0);
    display.print("%");

    // === SENSOR DATA (Right Column) ===
    // Noise Level
    display.setCursor(135, 95);
    display.print("Noise: ");
    display.print(noiseLevel);

    // Motion Count
    display.setCursor(135, 110);
    display.print("Motion: ");
    display.print(motionCount);

    // === FAN STATUS ===
    display.setCursor(5, 130);
    display.print("Fan: ");
    if (fanOn)
    {
        display.setTextColor(EPD_BLACK);
        display.print("ON");
    }
    else
    {
        display.setTextColor(EPD_BLACK);
        display.print("OFF");
    }

    // === BOTTOM INFO BAR ===
    display.drawFastHLine(0, 148, 264, EPD_BLACK);

    display.setTextColor(EPD_BLACK);
    display.setTextSize(1);
    display.setCursor(5, 155);
    display.print("Update #");
    display.print(updateCount);

    display.setCursor(135, 155);
    display.print("Time: ");
    display.print(millis() / 1000);
    display.print("s");

    // === STATUS INDICATORS ===
    display.setCursor(5, 165);
    display.setTextColor(EPD_RED);
    if (comfortScore < 50)
    {
        display.print("! LOW COMFORT !");
    }
    else if (comfortScore < 70)
    {
        display.setTextColor(EPD_BLACK);
        display.print("Moderate");
    }
    else
    {
        display.setTextColor(EPD_BLACK);
        display.print("Excellent!");
    }
}

int testNumber = 1;

void loop()
{
    unsigned long startTime = millis();

    Serial.println("═══════════════════════════════════════");
    Serial.print("  Update #");
    Serial.print(updateCount);
    Serial.println(": Drawing Weather Station UI...");
    Serial.println("═══════════════════════════════════════");
    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.println("°C");
    Serial.print("Humidity: ");
    Serial.print(humidity, 0);
    Serial.println("%");
    Serial.print("Noise Level: ");
    Serial.println(noiseLevel);
    Serial.print("Motion Count: ");
    Serial.println(motionCount);
    Serial.print("Comfort Score: ");
    Serial.println(comfortScore);
    Serial.print("Fan Status: ");
    Serial.println(fanOn ? "ON" : "OFF");
    Serial.println();

    // Draw the UI
    drawWeatherStationUI();

    // Refresh display
    Serial.println("→ Refreshing display (please wait ~15 sec)...");
    display.display();

    unsigned long elapsed = millis() - startTime;

    Serial.println("✓ Display updated!");
    Serial.print("Time taken: ");
    Serial.print(elapsed / 1000.0, 1);
    Serial.println(" seconds");
    Serial.println();

    // Simulate changing sensor data for next update
    updateCount++;
    temperature += random(-10, 15) / 10.0; // ±1.5°C variation
    if (temperature < 18.0)
        temperature = 18.0;
    if (temperature > 28.0)
        temperature = 28.0;

    humidity += random(-50, 50) / 10.0; // ±5% variation
    if (humidity < 30.0)
        humidity = 30.0;
    if (humidity > 80.0)
        humidity = 80.0;

    noiseLevel = random(80, 400);
    motionCount = random(0, 10);

    // Recalculate comfort score
    comfortScore = 100;
    if (temperature < 20.0 || temperature > 23.0)
        comfortScore -= 20;
    if (humidity < 40.0 || humidity > 60.0)
        comfortScore -= 15;
    if (noiseLevel > 300)
        comfortScore -= 25;
    if (motionCount > 5)
        comfortScore -= 10;
    if (comfortScore < 0)
        comfortScore = 0;

    // Fan control simulation
    fanOn = (temperature > 24.0);

    Serial.println("Next update in 30 seconds...\n");
    delay(30000);
}
