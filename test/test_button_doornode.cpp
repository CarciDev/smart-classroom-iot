/**
 * Mode Button Test for Door Node
 *
 * Tests the push button used to toggle between PASSWORD and STATUS modes
 *
 * Pin Configuration:
 * - Button: GPIO 23 (with internal pull-up)
 * - Button connects GPIO 23 to GND when pressed
 *
 * Expected Behavior:
 * 1. Detects button press (active LOW)
 * 2. Debounces button input (200ms)
 * 3. Uses interrupt-driven detection (FALLING edge)
 * 4. Counts button presses
 * 5. Prints state changes to serial monitor
 */

#include <Arduino.h>

// Button Pin Definition
#define BUTTON_PIN 23

// Debounce delay
#define BUTTON_DEBOUNCE_DELAY 200

// Button state tracking
volatile bool buttonPressed = false;
volatile unsigned long lastButtonPress = 0;
int buttonPressCount = 0;

// ISR for button press
void IRAM_ATTR buttonISR()
{
    unsigned long currentTime = millis();

    // Debounce check
    if (currentTime - lastButtonPress > BUTTON_DEBOUNCE_DELAY)
    {
        buttonPressed = true;
        lastButtonPress = currentTime;
    }
}

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=================================");
    Serial.println("   Mode Button Test - Door Node");
    Serial.println("=================================\n");

    Serial.println("Configuring GPIO 23 as button input...");
    Serial.println("Button configuration:");
    Serial.println("- Pin: GPIO 23");
    Serial.println("- Mode: INPUT_PULLUP");
    Serial.println("- Trigger: FALLING edge (active LOW)");
    Serial.println("- Debounce: 200ms\n");

    // Configure button pin
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    Serial.println("✓ GPIO 23 configured with internal pull-up");

    // Attach interrupt
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);
    Serial.println("✓ Interrupt attached (FALLING edge)");

    // Read initial state
    int initialState = digitalRead(BUTTON_PIN);
    Serial.printf("\nInitial button state: %s\n", initialState == HIGH ? "HIGH (not pressed)" : "LOW (pressed)");

    if (initialState == LOW)
    {
        Serial.println("⚠ Button appears to be pressed at startup");
        Serial.println("  Check wiring - ensure button is not stuck");
    }
    else
    {
        Serial.println("✓ Button is in idle state (HIGH)");
    }

    Serial.println("\n=================================");
    Serial.println("Test Ready:");
    Serial.println("=================================");
    Serial.println("Press the button to test...");
    Serial.println("Expected: Button press counter increments");
    Serial.println("Expected: \"Button pressed!\" message appears");
    Serial.println("Expected: 200ms debounce prevents double-triggers");
    Serial.println("=================================\n");
}

void loop()
{
    // Check if button was pressed (from ISR)
    if (buttonPressed)
    {
        buttonPressed = false;
        buttonPressCount++;

        Serial.println("=================================");
        Serial.printf("✓ BUTTON PRESSED! (Count: %d)\n", buttonPressCount);
        Serial.printf("Timestamp: %lu ms\n", millis());
        Serial.println("=================================\n");

        // Simulate mode toggle
        bool isPasswordMode = (buttonPressCount % 2 == 1);
        if (isPasswordMode)
        {
            Serial.println("→ Mode switched to: PASSWORD");
            Serial.println("  (Would display PIN on real system)");
        }
        else
        {
            Serial.println("→ Mode switched to: STATUS");
            Serial.println("  (Would display room status on real system)");
        }
        Serial.println();
    }

    // Periodic status report every 10 seconds
    static unsigned long lastStatusReport = 0;
    if (millis() - lastStatusReport > 10000)
    {
        lastStatusReport = millis();

        Serial.println("--- Status Report ---");
        Serial.printf("Button presses: %d\n", buttonPressCount);
        Serial.printf("Current state: %s\n", digitalRead(BUTTON_PIN) == HIGH ? "HIGH (idle)" : "LOW (pressed)");
        Serial.printf("Uptime: %lu seconds\n", millis() / 1000);
        Serial.println("--------------------\n");
    }

    // Test continuous reading (non-interrupt method for comparison)
    static int lastRawState = HIGH;
    int currentRawState = digitalRead(BUTTON_PIN);

    if (currentRawState != lastRawState && currentRawState == LOW)
    {
        // Button just pressed (raw, without interrupt)
        Serial.println("ℹ Raw button press detected (polling method)");
    }
    lastRawState = currentRawState;

    delay(10); // Small delay for stability
}
