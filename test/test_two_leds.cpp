/**
 * test_two_leds.cpp
 *
 * Test for 2 separate LEDs (Red + Green)
 * Combines them to make Yellow
 */

#include <Arduino.h>

// LED Pins - using safe GPIO pins
#define RED_LED_PIN 14    // Red LED
#define GREEN_LED_PIN 13  // Green LED

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║    2-LED TEST (Red + Green)           ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    Serial.println("⚠️  WIRING:");
    Serial.println("   Red LED:");
    Serial.printf("     (+) → GPIO %d → 220Ω resistor → LED (+) → GND\n", RED_LED_PIN);
    Serial.println("   Green LED:");
    Serial.printf("     (+) → GPIO %d → 220Ω resistor → LED (+) → GND\n\n", GREEN_LED_PIN);

    // Initialize pins
    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);

    // Start with both off
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);

    Serial.println("✅ LEDs initialized\n");
    Serial.println("Starting color cycle...\n");
    delay(1000);
}

void loop()
{
    // Test 1: RED only
    Serial.println("🔴 RED");
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, LOW);
    delay(2000);

    // Turn off
    Serial.println("⚫ OFF");
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    delay(1000);

    // Test 2: GREEN only
    Serial.println("🟢 GREEN");
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, HIGH);
    delay(2000);

    // Turn off
    Serial.println("⚫ OFF");
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    delay(1000);

    // Test 3: YELLOW (Both on)
    Serial.println("🟡 YELLOW (RED + GREEN)");
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(GREEN_LED_PIN, HIGH);
    delay(2000);

    // Turn off
    Serial.println("⚫ OFF");
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    delay(1000);

    Serial.println("\n--- Cycle complete ---\n");
    delay(500);
}
