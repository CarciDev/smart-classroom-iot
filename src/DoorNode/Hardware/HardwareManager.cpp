/**
 * HardwareManager.cpp
 *
 * Implementation of hardware management for Door Node
 */

#include "HardwareManager.h"

HardwareManager::HardwareManager() {}

bool HardwareManager::begin()
{
    Serial.println("\n=== Configuring GPIO Pins ===");

    // Configure pins
    pinMode(STATUS_LED_PIN, OUTPUT);
    // MODE_BUTTON_PIN removed - GPIO 0 needed for FINGERPRINT_TX (UART2)
    pinMode(DOOR_SENSOR_PIN, INPUT_PULLUP);
    // GPIO 34 (FINGERPRINT_WAKEUP) - not used, fingerprint uses polling

    digitalWrite(STATUS_LED_PIN, LOW);

    Serial.println("  ✓ GPIO configured");

    return true;
}

bool HardwareManager::isDoorOpen() const
{
    return digitalRead(DOOR_SENSOR_PIN) == LOW; // Active LOW
}
