/**
 * main_weather_station.cpp
 *
 * TTGO LoRa32 Weather Station
 * Main program entry point for environmental monitoring
 */

#include <Arduino.h>
#include "WeatherStation.h"

// Create weather station instance
WeatherStation weatherStation;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║   TTGO LoRa32 Weather Station         ║");
    Serial.println("║   Environmental Monitoring v1.0       ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    // Initialize weather station
    if (!weatherStation.begin())
    {
        Serial.println("❌ Weather Station initialization failed!");
        while (1)
        {
            delay(1000);
        }
    }

    Serial.println("✅ Weather Station ready!\n");
    Serial.println("📋 Operation:");
    Serial.println("   - Sensor readings every 5 seconds (30-sec aggregation)");
    Serial.println("   - Comfort score calculation every 60 seconds");
    Serial.println("   - LoRa transmission every 60 seconds @ 915 MHz");
    Serial.println("   - Display update every 60 seconds");
    Serial.println("   - Automatic fan control based on temperature & occupancy\n");
}

void loop()
{
    weatherStation.update();
}
