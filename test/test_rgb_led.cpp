/**
 * test_rgb_led.cpp
 *
 * Simple isolated test for WS2812B RGB LED
 * Tests different pins and color orders to find what works
 */

#include <Arduino.h>
#include <FastLED.h>

// Test different pins - uncomment the one you want to test
// #define LED_PIN 13  // Try this first
// #define LED_PIN 14 // Alternative
//#define LED_PIN 21 // Alternative
 #define LED_PIN 22  // Alternative

#define NUM_LEDS 1
#define BRIGHTNESS 255

CRGB leds[NUM_LEDS];

void setup()
{
    Serial.begin(115200);
    delay(2000); // Wait for serial monitor

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║    WS2812B RGB LED TEST                ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    Serial.printf("Testing LED on GPIO %d\n", LED_PIN);
    Serial.printf("Brightness: %d/255\n", BRIGHTNESS);
    Serial.printf("Number of LEDs: %d\n\n", NUM_LEDS);

    // Initialize FastLED - trying GRB color order (most common)
    Serial.println("Initializing FastLED with GRB color order...");
    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.clear();
    FastLED.show();

    Serial.println("✅ FastLED initialized\n");
    Serial.println("Starting color test loop...");
    Serial.println("Watch your LED - it should cycle through colors\n");
}

void loop()
{
    // Test 1: RED
    Serial.println("🔴 RED");
    leds[0] = CRGB::Red;
    FastLED.show();
    delay(1000);

    // Test 2: GREEN
    Serial.println("🟢 GREEN");
    leds[0] = CRGB::Green;
    FastLED.show();
    delay(1000);

    // Test 3: BLUE
    Serial.println("🔵 BLUE");
    leds[0] = CRGB::Blue;
    FastLED.show();
    delay(1000);

    // Test 4: YELLOW
    Serial.println("🟡 YELLOW");
    leds[0] = CRGB::Yellow;
    FastLED.show();
    delay(1000);

    // Test 5: CYAN
    Serial.println("🔷 CYAN");
    leds[0] = CRGB::Cyan;
    FastLED.show();
    delay(1000);

    // Test 6: MAGENTA
    Serial.println("🟣 MAGENTA");
    leds[0] = CRGB::Magenta;
    FastLED.show();
    delay(1000);

    // Test 7: WHITE
    Serial.println("⚪ WHITE");
    leds[0] = CRGB::White;
    FastLED.show();
    delay(1000);

    // Test 8: OFF
    Serial.println("⚫ OFF");
    leds[0] = CRGB::Black;
    FastLED.show();
    delay(1000);

    Serial.println("\n--- Cycle complete, repeating... ---\n");
}
