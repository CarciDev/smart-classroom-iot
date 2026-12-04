/**
 * HardwareManager.h
 *
 * Manages GPIO initialization and hardware pin states
 * Centralizes hardware access for Door Node
 */

#ifndef HARDWARE_MANAGER_H
#define HARDWARE_MANAGER_H

#include <Arduino.h>

// Pin definitions
#define STATUS_LED_PIN 2
// MODE_BUTTON removed - GPIO 0 needed for FINGERPRINT_TX
#define DOOR_SENSOR_PIN 34
// FINGERPRINT_WAKEUP removed - using polling mode instead of interrupts

class HardwareManager
{
public:
    HardwareManager();

    // Initialize all GPIO pins
    bool begin();

    // GPIO State
    bool isDoorOpen() const;
};

#endif // HARDWARE_MANAGER_H
