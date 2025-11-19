/**
 * test_sound.cpp
 *
 * Individual test for KY-038 Sound Sensor
 * Pin: GPIO 36 (ADC1_CH0)
 */

#include <Arduino.h>

#define SOUND_PIN 36

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║      KY-038 Sound Sensor Test          ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Pin: GPIO 36 (ADC1_CH0)");
    Serial.println("Wiring:");
    Serial.println("  KY-038 + → 5V (or 3.3V)");
    Serial.println("  KY-038 G → GND");
    Serial.println("  KY-038 AO → GPIO 36");
    Serial.println("  KY-038 DO → Not connected");
    Serial.println();

    pinMode(SOUND_PIN, INPUT);

    Serial.println("Sound sensor initialized.");
    Serial.println("👏 CLAP or TALK LOUDLY to test!");
    Serial.println("Reading sound levels...\n");
}

void loop()
{
    int soundLevel = analogRead(SOUND_PIN);

    // Create visual bar
    int bars = map(soundLevel, 0, 4095, 0, 40);

    Serial.print("Sound: ");
    Serial.print(soundLevel);
    Serial.print(" / 4095  [");

    for (int i = 0; i < bars; i++)
    {
        Serial.print("█");
    }
    for (int i = bars; i < 40; i++)
    {
        Serial.print(" ");
    }
    Serial.print("]");

    // Show status
    if (soundLevel > 3000)
    {
        Serial.println("  🔊 LOUD!");
    }
    else if (soundLevel > 2000)
    {
        Serial.println("  🔉 Medium");
    }
    else
    {
        Serial.println("  🔈 Quiet");
    }

    delay(100);
}
