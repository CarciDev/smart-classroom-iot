/**
 * HardwareManager.cpp
 *
 * Implementation of hardware management for Door Node
 */

#include "HardwareManager.h"

// Static members
volatile bool HardwareManager::buttonPressed = false;
volatile bool HardwareManager::fingerprintDetected = false;
HardwareManager *HardwareManager::instance = nullptr;

HardwareManager::HardwareManager()
    : lastButtonPress(0)
{
    instance = this;
}

bool HardwareManager::begin()
{
    Serial.println("\n=== Configuring GPIO Pins ===");

    // Configure pins
    pinMode(STATUS_LED_PIN, OUTPUT);
    // MODE_BUTTON_PIN removed - GPIO 0 needed for FINGERPRINT_TX (UART2)
    pinMode(DOOR_SENSOR_PIN, INPUT_PULLUP);
    // GPIO 34 (FINGERPRINT_WAKEUP) - not used, fingerprint uses polling

    digitalWrite(STATUS_LED_PIN, LOW);

    // Setup interrupts
    // Button interrupt removed - GPIO 0 conflict with fingerprint UART
    // Fingerprint interrupt disabled - using continuous polling instead

    Serial.println("  ✓ GPIO configured");
    Serial.println("  ✓ Interrupts configured");

    return true;
}

bool HardwareManager::isDoorOpen() const
{
    return digitalRead(DOOR_SENSOR_PIN) == LOW; // Active LOW
}

void HardwareManager::setStatusLED(bool state)
{
    digitalWrite(STATUS_LED_PIN, state ? HIGH : LOW);
}

bool HardwareManager::checkButtonPress()
{
    if (buttonPressed)
    {
        unsigned long now = millis();
        if (now - lastButtonPress >= BUTTON_DEBOUNCE_DELAY)
        {
            lastButtonPress = now;
            return true;
        }
    }
    return false;
}

void HardwareManager::resetButtonFlag()
{
    buttonPressed = false;
}

void IRAM_ATTR HardwareManager::buttonISR()
{
    buttonPressed = true;
}

void IRAM_ATTR HardwareManager::fingerprintWakeupISR()
{
    fingerprintDetected = true;
}
