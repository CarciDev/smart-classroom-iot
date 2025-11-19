/**
 * test_dht22.cpp
 *
 * Individual test for DHT11/DHT22 Temperature/Humidity Sensor
 * Pin: GPIO 22
 * Requires: 4.7kΩ pullup resistor between GPIO 22 and 3.3V
 */

#include <Arduino.h>
#include <DHT.h>

#define DHT_PIN 22
#define DHT_TYPE DHT11 // Change to DHT22 if you have that sensor

DHT dht(DHT_PIN, DHT_TYPE);

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║   DHT11/DHT22 Temperature/Humidity     ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Pin: GPIO 22");
    Serial.println("Sensor Type: DHT11 (change DHT_TYPE if using DHT22)");
    Serial.println("Wiring:");
    Serial.println("  DHT VCC → 3.3V");
    Serial.println("  DHT DATA → GPIO 22 (with 4.7kΩ pullup to 3.3V)");
    Serial.println("  DHT GND → GND");
    Serial.println();

    dht.begin();
    Serial.println("DHT sensor initialized. Reading every 2 seconds...\n");
}

void loop()
{
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    Serial.println("─────────────────────────────────────");

    if (isnan(temperature))
    {
        Serial.println("❌ Temperature: READ FAILED");
        Serial.println("   Check wiring and pullup resistor!");
    }
    else
    {
        Serial.print("✓ Temperature: ");
        Serial.print(temperature, 1);
        Serial.println(" °C");
    }

    if (isnan(humidity))
    {
        Serial.println("❌ Humidity: READ FAILED");
        Serial.println("   Check wiring and pullup resistor!");
    }
    else
    {
        Serial.print("✓ Humidity: ");
        Serial.print(humidity, 1);
        Serial.println(" %");
    }

    if (!isnan(temperature) && !isnan(humidity))
    {
        Serial.println("\n🎉 DHT sensor working correctly!");
    }
    else
    {
        Serial.println("\n⚠️  DHT sensor NOT WORKING - Fix wiring");
    }

    delay(2000);
}
