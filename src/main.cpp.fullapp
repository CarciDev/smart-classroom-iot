/**
 * test_pir.cpp
 *
 * Individual test for HC-SR501 PIR Motion Sensor
 * Pin: GPIO 25
 */

#include <Arduino.h>

#define PIR_PIN 25

volatile bool motionDetected = false;
volatile unsigned long lastMotionTime = 0;
int motionCount = 0;

void IRAM_ATTR motionISR()
{
    unsigned long currentTime = millis();
    if (currentTime - lastMotionTime > 500)
    { // 500ms debounce
        motionDetected = true;
        lastMotionTime = currentTime;
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║      PIR Motion Sensor Test            ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Pin: GPIO 25");
    Serial.println("Wiring:");
    Serial.println("  PIR VCC → 5V (or 3.3V)");
    Serial.println("  PIR OUT → GPIO 25");
    Serial.println("  PIR GND → GND");
    Serial.println();

    pinMode(PIR_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionISR, RISING);

    Serial.println("PIR sensor initialized.");
    Serial.println("👋 WAVE YOUR HAND in front of sensor!");
    Serial.println("Waiting for motion...\n");
}

void loop()
{
    if (motionDetected)
    {
        motionCount++;
        Serial.print("🔔 Motion #");
        Serial.print(motionCount);
        Serial.print(" detected at ");
        Serial.print(millis() / 1000);
        Serial.println(" seconds");
        Serial.println("   ✓ PIR sensor is WORKING!");
        motionDetected = false;
    }

    delay(10);
}
