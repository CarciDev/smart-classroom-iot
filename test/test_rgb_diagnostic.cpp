/**
 * test_rgb_diagnostic.cpp
 *
 * Simple RGB LED test - manually change TEST_PIN to try different pins
 * INSTRUCTIONS: Edit TEST_PIN below to try different GPIO pins
 */

#include <Arduino.h>
#include <FastLED.h>

// ⚠️ CHANGE THIS PIN TO TEST DIFFERENT GPIOs
// Try these pins one at a time: 13, 14, 21, 22, 25, 2, 4, 15, 12
#define TEST_PIN 13

#define NUM_LEDS 1
#define BRIGHTNESS 255

CRGB leds[NUM_LEDS];

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n\n╔═══════════════════════════════════════════╗");
    Serial.println("║  WS2812B RGB LED SIMPLE TEST             ║");
    Serial.println("╚═══════════════════════════════════════════╝\n");

    Serial.printf("Testing GPIO %d\n\n", TEST_PIN);

    Serial.println("⚠️  WIRING:");
    Serial.println("   VCC → TTGO 5V");
    Serial.println("   GND → TTGO GND");
    Serial.printf("   DIN → GPIO %d\n\n", TEST_PIN);

    // Basic GPIO test first
    Serial.println("Step 1: Basic GPIO test...");
    pinMode(TEST_PIN, OUTPUT);

    Serial.println("  Setting pin HIGH");
    digitalWrite(TEST_PIN, HIGH);
    delay(1000);

    Serial.println("  Setting pin LOW");
    digitalWrite(TEST_PIN, LOW);
    delay(1000);

    Serial.println("  ✅ GPIO works\n");

    // Initialize FastLED
    Serial.println("Step 2: Initializing FastLED...");
    Serial.println("  Trying GRB color order first");

    FastLED.addLeds<WS2812B, TEST_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.clear();
    FastLED.show();

    Serial.println("  ✅ FastLED initialized\n");
    Serial.println("Starting color cycle...\n");
}

void loop()
{
    // Cycle through colors
    Serial.println("🔴 RED");
    leds[0] = CRGB::Red;
    FastLED.show();
    delay(1500);

    Serial.println("🟢 GREEN");
    leds[0] = CRGB::Green;
    FastLED.show();
    delay(1500);

    Serial.println("🔵 BLUE");
    leds[0] = CRGB::Blue;
    FastLED.show();
    delay(1500);

    Serial.println("🟡 YELLOW");
    leds[0] = CRGB::Yellow;
    FastLED.show();
    delay(1500);

    Serial.println("⚪ WHITE");
    leds[0] = CRGB::White;
    FastLED.show();
    delay(1500);

    Serial.println("⚫ OFF");
    leds[0] = CRGB::Black;
    FastLED.show();
    delay(1500);

    Serial.println("\n--- Cycle complete ---\n");
    delay(500);
}
