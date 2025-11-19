/**
 * test_buttons.cpp
 *
 * Individual test for Push Buttons
 * Pins: GPIO 34 (GOOD), GPIO 39 (BAD)
 * Requires: 10kΩ pullup resistors to 3.3V for each button
 */

#include <Arduino.h>

#define BUTTON_GOOD 34
#define BUTTON_BAD 39

volatile bool button1Pressed = false;
volatile bool button2Pressed = false;
volatile unsigned long lastButton1Time = 0;
volatile unsigned long lastButton2Time = 0;

int button1Count = 0;
int button2Count = 0;

void IRAM_ATTR button1ISR()
{
    unsigned long currentTime = millis();
    if (currentTime - lastButton1Time > 200)
    { // 200ms debounce
        button1Pressed = true;
        lastButton1Time = currentTime;
    }
}

void IRAM_ATTR button2ISR()
{
    unsigned long currentTime = millis();
    if (currentTime - lastButton2Time > 200)
    { // 200ms debounce
        button2Pressed = true;
        lastButton2Time = currentTime;
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║         Push Buttons Test              ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Pins: GPIO 34 (GOOD), GPIO 39 (BAD)");
    Serial.println("Wiring (CRITICAL - needs external pullups):");
    Serial.println("  Button 1 (GOOD):");
    Serial.println("    One side → GPIO 34");
    Serial.println("    Other side → GND");
    Serial.println("    10kΩ resistor between GPIO 34 and 3.3V");
    Serial.println();
    Serial.println("  Button 2 (BAD):");
    Serial.println("    One side → GPIO 39");
    Serial.println("    Other side → GND");
    Serial.println("    10kΩ resistor between GPIO 39 and 3.3V");
    Serial.println();

    pinMode(BUTTON_GOOD, INPUT);
    pinMode(BUTTON_BAD, INPUT);

    attachInterrupt(digitalPinToInterrupt(BUTTON_GOOD), button1ISR, FALLING);
    attachInterrupt(digitalPinToInterrupt(BUTTON_BAD), button2ISR, FALLING);

    Serial.println("Buttons initialized.");
    Serial.println("Press buttons to test!\n");

    // Test initial state
    delay(500);
    int state1 = digitalRead(BUTTON_GOOD);
    int state2 = digitalRead(BUTTON_BAD);

    Serial.println("Initial state check:");
    Serial.print("  Button 1 (GPIO 34): ");
    Serial.println(state1 == HIGH ? "HIGH ✓ (pullup working)" : "LOW ✗ (check pullup!)");
    Serial.print("  Button 2 (GPIO 39): ");
    Serial.println(state2 == HIGH ? "HIGH ✓ (pullup working)" : "LOW ✗ (check pullup!)");
    Serial.println();
}

void loop()
{
    if (button1Pressed)
    {
        button1Count++;
        Serial.print("✓ Button 1 (GOOD) pressed! Count: ");
        Serial.println(button1Count);
        button1Pressed = false;
    }

    if (button2Pressed)
    {
        button2Count++;
        Serial.print("✓ Button 2 (BAD) pressed! Count: ");
        Serial.println(button2Count);
        button2Pressed = false;
    }

    delay(10);
}
