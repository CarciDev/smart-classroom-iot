/**
 * Status LED Test for Door Node
 *
 * Tests the LED used to indicate room state visually
 *
 * Pin Configuration:
 * - LED: GPIO 26 (with 220Ω-330Ω resistor to LED anode)
 * - LED cathode connects to GND
 *
 * Expected Behavior:
 * 1. Tests all LED patterns for different room states
 * 2. Solid ON - Available/In Session
 * 3. Slow blink (1s) - Warning state
 * 4. Fast blink (250ms) - Alert state
 * 5. OFF - No signal
 */

#include <Arduino.h>

// LED Pin Definition
#define STATUS_LED_PIN 26

// Blink patterns
#define SLOW_BLINK_INTERVAL 1000 // 1 second
#define FAST_BLINK_INTERVAL 250  // 250ms

// Room states
enum RoomState
{
    STATE_AVAILABLE,
    STATE_IN_SESSION,
    STATE_WARNING,
    STATE_ALERT,
    STATE_NO_SIGNAL
};

RoomState currentState = STATE_AVAILABLE;
unsigned long stateStartTime = 0;

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=================================");
    Serial.println("   Status LED Test - Door Node");
    Serial.println("=================================\n");

    Serial.println("Configuring GPIO 26 as LED output...");
    Serial.println("LED configuration:");
    Serial.println("- Pin: GPIO 26");
    Serial.println("- Mode: OUTPUT");
    Serial.println("- Resistor: 220Ω-330Ω (required!)");
    Serial.println("- Connection: GPIO 26 → Resistor → LED anode (+)");
    Serial.println("              LED cathode (-) → GND\n");

    // Configure LED pin
    pinMode(STATUS_LED_PIN, OUTPUT);
    digitalWrite(STATUS_LED_PIN, LOW);
    Serial.println("✓ GPIO 26 configured as output");

    // Test LED connectivity
    Serial.println("\nTesting LED connectivity...");
    Serial.println("LED should blink 5 times rapidly");

    for (int i = 0; i < 5; i++)
    {
        digitalWrite(STATUS_LED_PIN, HIGH);
        delay(200);
        digitalWrite(STATUS_LED_PIN, LOW);
        delay(200);
        Serial.printf("  Blink %d/5\n", i + 1);
    }

    Serial.println("✓ LED connectivity test complete");

    Serial.println("\n=================================");
    Serial.println("Test Sequence:");
    Serial.println("=================================");
    Serial.println("1. AVAILABLE (Solid ON) - 5 seconds");
    Serial.println("2. IN SESSION (Solid ON) - 5 seconds");
    Serial.println("3. WARNING (Slow blink 1s) - 5 seconds");
    Serial.println("4. ALERT (Fast blink 250ms) - 5 seconds");
    Serial.println("5. NO SIGNAL (OFF) - 5 seconds");
    Serial.println("=================================\n");

    currentState = STATE_AVAILABLE;
    stateStartTime = millis();
}

void updateLED(RoomState state)
{
    static unsigned long lastBlinkTime = 0;
    static bool ledState = false;

    unsigned long currentTime = millis();

    switch (state)
    {
    case STATE_AVAILABLE:
    case STATE_IN_SESSION:
        // Solid ON
        digitalWrite(STATUS_LED_PIN, HIGH);
        break;

    case STATE_WARNING:
        // Slow blink (1 second)
        if (currentTime - lastBlinkTime >= SLOW_BLINK_INTERVAL)
        {
            ledState = !ledState;
            digitalWrite(STATUS_LED_PIN, ledState ? HIGH : LOW);
            lastBlinkTime = currentTime;
        }
        break;

    case STATE_ALERT:
        // Fast blink (250ms)
        if (currentTime - lastBlinkTime >= FAST_BLINK_INTERVAL)
        {
            ledState = !ledState;
            digitalWrite(STATUS_LED_PIN, ledState ? HIGH : LOW);
            lastBlinkTime = currentTime;
        }
        break;

    case STATE_NO_SIGNAL:
        // OFF
        digitalWrite(STATUS_LED_PIN, LOW);
        break;
    }
}

void loop()
{
    unsigned long currentTime = millis();

    // Cycle through states every 5 seconds
    if (currentTime - stateStartTime >= 5000)
    {
        stateStartTime = currentTime;

        // Move to next state
        switch (currentState)
        {
        case STATE_AVAILABLE:
            currentState = STATE_IN_SESSION;
            Serial.println("\n→ State: IN SESSION (Solid ON)");
            break;

        case STATE_IN_SESSION:
            currentState = STATE_WARNING;
            Serial.println("\n→ State: WARNING (Slow blink - 1s interval)");
            break;

        case STATE_WARNING:
            currentState = STATE_ALERT;
            Serial.println("\n→ State: ALERT (Fast blink - 250ms interval)");
            break;

        case STATE_ALERT:
            currentState = STATE_NO_SIGNAL;
            Serial.println("\n→ State: NO SIGNAL (OFF)");
            break;

        case STATE_NO_SIGNAL:
            currentState = STATE_AVAILABLE;
            Serial.println("\n→ State: AVAILABLE (Solid ON)");
            Serial.println("\n=================================");
            Serial.println("Test cycle complete! Repeating...");
            Serial.println("=================================\n");
            break;
        }
    }

    // Update LED based on current state
    updateLED(currentState);

    // Small delay for stability
    delay(10);
}
