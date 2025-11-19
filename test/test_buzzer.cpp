/**
 * test_buzzer.cpp
 *
 * Individual test for Buzzer
 * Pin: GPIO 2
 * Requires: 100Ω resistor between GPIO 2 and buzzer positive
 */

#include <Arduino.h>

#define BUZZER_PIN 2

void playTone(int frequency, int duration)
{
    tone(BUZZER_PIN, frequency);
    delay(duration);
    noTone(BUZZER_PIN);
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║           Buzzer Test                  ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Pin: GPIO 2");
    Serial.println("Wiring:");
    Serial.println("  Buzzer + → GPIO 2 (through 100Ω resistor)");
    Serial.println("  Buzzer - → GND");
    Serial.println();

    pinMode(BUZZER_PIN, OUTPUT);

    Serial.println("Buzzer initialized.");
    Serial.println("🔊 Playing test tones...\n");
    delay(1000);
}

void loop()
{
    Serial.println("Playing musical scale (C Major):");
    Serial.println("─────────────────────────────────────");

    int notes[] = {262, 294, 330, 349, 392, 440, 494, 523};
    String noteNames[] = {"C", "D", "E", "F", "G", "A", "B", "C"};

    for (int i = 0; i < 8; i++)
    {
        Serial.print("  Note: ");
        Serial.print(noteNames[i]);
        Serial.print(" (");
        Serial.print(notes[i]);
        Serial.println(" Hz)");
        playTone(notes[i], 400);
        delay(100);
    }

    Serial.println("\n✓ If you heard 8 tones, buzzer is working!");
    Serial.println("Repeating in 5 seconds...\n");
    delay(5000);
}
