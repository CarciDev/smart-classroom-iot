/**
 * StateManager.cpp
 *
 * Implementation of room state management with general-purpose LED control
 */

#include "StateManager.h"

StateManager::StateManager(NanoController *nano, ScheduleManager *scheduler)
    : nano(nano),
      scheduler(scheduler),
      currentMode(LED_OFF),
      targetR(0),
      targetG(0),
      targetB(0),
      lastBlink(0),
      ledState(false),
      flashCycle(0)
{
}

RoomState StateManager::determineRoomState(uint8_t occupancy,
                                           unsigned long lastPacketTime)
{
    unsigned long age = millis() - lastPacketTime;

    // No signal if data is too old or never received
    if (age > PACKET_TIMEOUT || lastPacketTime == 0)
    {
        return STATE_NO_SIGNAL;
    }

    // Check if class is in session (highest priority after no signal)
    if (scheduler && scheduler->isClassInSession())
    {
        return STATE_IN_SESSION;
    }

    // Check occupancy
    if (occupancy > 0)
    {
        return STATE_OCCUPIED;
    }

    // Default: available
    return STATE_AVAILABLE;
}

void StateManager::setLED(LEDMode mode, uint8_t r, uint8_t g, uint8_t b)
{
    // Only reset if mode or color changed (prevents resetting blink timer)
    if (currentMode == mode && targetR == r && targetG == g && targetB == b)
    {
        return; // No change, don't reset
    }

    currentMode = mode;
    targetR = r;
    targetG = g;
    targetB = b;

    // Reset blink state when changing modes
    lastBlink = millis();
    ledState = false;
    flashCycle = 0;

    // For solid mode or off, set immediately
    if (mode == LED_SOLID)
    {
        if (nano)
        {
            nano->setRGB(r, g, b);
        }
        ledState = true;
    }
    else if (mode == LED_OFF)
    {
        if (nano)
        {
            nano->setRGB(0, 0, 0);
        }
        ledState = false;
    }
    else if (mode == LED_FLASH_MULTI)
    {
        // Start multi-flash immediately with first color
        if (nano)
        {
            nano->setRGB(255, 0, 0); // Red
        }
        flashCycle = 0;
    }
    else
    {
        // For other blink modes, start with LED on
        if (nano)
        {
            nano->setRGB(r, g, b);
        }
        ledState = true;
    }
}

unsigned long StateManager::getBlinkInterval() const
{
    switch (currentMode)
    {
    case LED_BLINK_SLOW:
        return 1000; // 1 second
    case LED_BLINK_MEDIUM:
        return 500; // 0.5 seconds
    case LED_BLINK_FAST:
        return 250; // 0.25 seconds
    case LED_FLASH_MULTI:
        return 200; // 0.2 seconds for multi-color flash
    default:
        return 0;
    }
}

void StateManager::updateLED()
{
    if (!nano)
        return;

    unsigned long interval = getBlinkInterval();

    // No blinking needed for solid or off modes
    if (interval == 0)
        return;

    // Check if it's time to toggle
    if (millis() - lastBlink < interval)
        return;

    lastBlink = millis();

    // Handle multi-color flash
    if (currentMode == LED_FLASH_MULTI)
    {
        flashCycle = (flashCycle + 1) % 3;

        switch (flashCycle)
        {
        case 0:
            nano->setRGB(255, 0, 0); // Red
            break;
        case 1:
            nano->setRGB(255, 165, 0); // Orange
            break;
        case 2:
            nano->setRGB(255, 255, 255); // White
            break;
        }
        return;
    }

    // Handle simple blinking (toggle on/off)
    ledState = !ledState;

    if (ledState)
    {
        nano->setRGB(targetR, targetG, targetB);
    }
    else
    {
        nano->setRGB(0, 0, 0); // Off
    }
}

void StateManager::updateStatusLED(RoomState state, NotificationLog* activeNotification)
{
    if (!nano)
        return;

    // If there's an active notification, override the normal state
    if (activeNotification != nullptr)
    {
        updateNotificationLED(activeNotification->type);
        return;
    }

    // Otherwise, use room state to determine LED
    switch (state)
    {
    case STATE_AVAILABLE:
        // Blue solid - Room available
        setLED(LED_SOLID, 0, 0, 255);
        break;

    case STATE_IN_SESSION:
        // Purple solid - Class in session
        setLED(LED_SOLID, 128, 0, 128);
        break;

    case STATE_OCCUPIED:
        // Blue solid - Treat occupied same as available (no green LED indicator)
        setLED(LED_SOLID, 0, 0, 255);
        break;

    case STATE_NO_SIGNAL:
        // LED off - No signal
        setLED(LED_OFF, 0, 0, 0);
        break;
    }
}

void StateManager::updateNotificationLED(NotificationType type)
{
    if (!nano)
        return;

    switch (type)
    {
    case NOTIF_WARNING:
        // Medium blink yellow for warning
        setLED(LED_BLINK_MEDIUM, 255, 255, 0);
        break;

    case NOTIF_ALERT:
        // Fast flash red/orange/white for alert
        setLED(LED_FLASH_MULTI, 255, 0, 0);
        break;
    }
}
