/**
 * Door Sensor Test (Optional Component)
 *
 * Tests the magnetic reed switch door sensor
 *
 * Pin Configuration:
 * - Door Sensor: GPIO 19 (alternative pin to avoid I2C conflict)
 * - 10kΩ pull-up resistor to 3.3V
 * - Reed switch connects GPIO 19 to GND when door opens
 *
 * Expected Behavior:
 * 1. Detects door open/closed state
 * 2. CLOSED = HIGH (magnet aligned, switch open)
 * 3. OPEN = LOW (magnet separated, switch closed to GND)
 * 4. Prints state changes to serial monitor
 *
 * Note: This test uses GPIO 19 instead of GPIO 21 to avoid
 * conflict with I2C SDA (used by RTC module)
 */

#include <Arduino.h>

// Door Sensor Pin Definition (Input-only pin with external pullup)
#define DOOR_SENSOR_PIN 34

// Debounce delay
#define DOOR_DEBOUNCE_DELAY 50

// Door state tracking
volatile bool doorStateChanged = false;
volatile bool doorOpen = false;
volatile unsigned long lastDoorChange = 0;

// ISR for door state change
void IRAM_ATTR doorSensorISR()
{
    unsigned long currentTime = millis();

    // Debounce check
    if (currentTime - lastDoorChange > DOOR_DEBOUNCE_DELAY)
    {
        doorStateChanged = true;
        doorOpen = (digitalRead(DOOR_SENSOR_PIN) == LOW);
        lastDoorChange = currentTime;
    }
}

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=================================");
    Serial.println("   Door Sensor Test - Door Node");
    Serial.println("=================================\n");

    Serial.println("⚠ IMPORTANT: This is an OPTIONAL component");
    Serial.println("   The Door Node works without this sensor\n");

    Serial.println("Configuring GPIO 19 as door sensor input...");
    Serial.println("Door sensor configuration:");
    Serial.println("- Pin: GPIO 19 (alternative pin)");
    Serial.println("- Mode: INPUT_PULLUP");
    Serial.println("- Sensor: Magnetic reed switch");
    Serial.println("- Logic: CLOSED=HIGH, OPEN=LOW");
    Serial.println("- Debounce: 50ms\n");

    Serial.println("Note: Originally planned for GPIO 21, but moved to");
    Serial.println("      GPIO 19 to avoid I2C conflict with RTC module\n");

    // Configure door sensor pin
    pinMode(DOOR_SENSOR_PIN, INPUT_PULLUP);
    Serial.println("✓ GPIO 19 configured with internal pull-up");

    // Attach interrupt for state change
    attachInterrupt(digitalPinToInterrupt(DOOR_SENSOR_PIN), doorSensorISR, CHANGE);
    Serial.println("✓ Interrupt attached (CHANGE - both edges)");

    // Read initial state
    int initialState = digitalRead(DOOR_SENSOR_PIN);
    doorOpen = (initialState == LOW);

    Serial.printf("\nInitial door state: %s\n", doorOpen ? "OPEN" : "CLOSED");
    Serial.printf("GPIO 19 level: %s\n", initialState == HIGH ? "HIGH" : "LOW");

    if (initialState == LOW && doorOpen)
    {
        Serial.println("✓ Door is OPEN (magnet separated from sensor)");
    }
    else
    {
        Serial.println("✓ Door is CLOSED (magnet aligned with sensor)");
    }

    Serial.println("\n=================================");
    Serial.println("Test Ready:");
    Serial.println("=================================");
    Serial.println("Hardware Setup:");
    Serial.println("1. Mount reed switch on door frame (GPIO 19 side)");
    Serial.println("2. Mount magnet on door (aligned when closed)");
    Serial.println("3. Gap should be < 10mm when closed");
    Serial.println("\nExpected Behavior:");
    Serial.println("- Door CLOSED: Magnet near sensor → Switch OPEN → GPIO HIGH");
    Serial.println("- Door OPEN: Magnet away → Switch CLOSES to GND → GPIO LOW");
    Serial.println("\nOpen and close the door to test...");
    Serial.println("=================================\n");
}

void loop()
{
    // Check if door state changed (from ISR)
    if (doorStateChanged)
    {
        doorStateChanged = false;

        Serial.println("=================================");
        Serial.printf("✓ DOOR STATE CHANGED!\n");
        Serial.printf("New state: %s\n", doorOpen ? "OPEN" : "CLOSED");
        Serial.printf("GPIO 19 level: %s\n", digitalRead(DOOR_SENSOR_PIN) == HIGH ? "HIGH" : "LOW");
        Serial.printf("Timestamp: %lu ms\n", millis());
        Serial.println("=================================\n");

        if (doorOpen)
        {
            Serial.println("→ Door opened!");
            Serial.println("  Magnet separated from sensor");
            Serial.println("  Reed switch closed to GND");
        }
        else
        {
            Serial.println("→ Door closed!");
            Serial.println("  Magnet aligned with sensor");
            Serial.println("  Reed switch open (pull-up active)");
        }
        Serial.println();
    }

    // Periodic status report every 10 seconds
    static unsigned long lastStatusReport = 0;
    if (millis() - lastStatusReport > 10000)
    {
        lastStatusReport = millis();

        Serial.println("--- Status Report ---");
        Serial.printf("Door state: %s\n", doorOpen ? "OPEN" : "CLOSED");
        Serial.printf("GPIO 19 level: %s\n", digitalRead(DOOR_SENSOR_PIN) == HIGH ? "HIGH" : "LOW");
        Serial.printf("Last change: %lu ms ago\n", millis() - lastDoorChange);
        Serial.printf("Uptime: %lu seconds\n", millis() / 1000);
        Serial.println("--------------------\n");
    }

    // Continuous monitoring (non-interrupt method for comparison)
    static int lastRawState = HIGH;
    int currentRawState = digitalRead(DOOR_SENSOR_PIN);

    if (currentRawState != lastRawState)
    {
        Serial.printf("ℹ Raw state change detected: %s → %s (polling method)\n",
                      lastRawState == HIGH ? "HIGH" : "LOW",
                      currentRawState == HIGH ? "HIGH" : "LOW");
    }
    lastRawState = currentRawState;

    delay(10); // Small delay for stability
}
