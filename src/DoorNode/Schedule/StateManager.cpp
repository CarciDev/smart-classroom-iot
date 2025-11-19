/**
 * StateManager.cpp
 *
 * Implementation of room state management
 */

#include "StateManager.h"

StateManager::StateManager(NanoController *nano, ScheduleManager *scheduler)
    : nano(nano),
      scheduler(scheduler),
      lastBlink(0),
      ledState(false)
{
}

RoomState StateManager::determineRoomState(uint8_t occupancy,
                                           uint8_t comfortScore,
                                           unsigned long lastPacketTime)
{
    unsigned long age = millis() - lastPacketTime;

    // No signal if data is too old or never received
    if (age > PACKET_TIMEOUT || lastPacketTime == 0)
    {
        return STATE_NO_SIGNAL;
    }

    // Empty room
    if (occupancy == 0)
    {
        return STATE_AVAILABLE;
    }

    // Poor comfort conditions
    if (comfortScore < 50)
    {
        return STATE_ALERT;
    }

    // Fair comfort conditions
    if (comfortScore < 70)
    {
        return STATE_WARNING;
    }

    // Check if class is in session
    if (scheduler && scheduler->isClassInSession())
    {
        return STATE_IN_SESSION;
    }

    // Default: occupied and comfortable
    return STATE_AVAILABLE;
}

void StateManager::updateStatusLED(RoomState state)
{
    if (!nano)
        return;

    switch (state)
    {
    case STATE_AVAILABLE:
        nano->setRGB(0, 0, 255); // Blue - Available
        break;

    case STATE_IN_SESSION:
        nano->setRGB(128, 0, 128); // Purple - In session
        break;

    case STATE_WARNING:
        // Slow blink yellow
        if (millis() - lastBlink > 1000)
        {
            ledState = !ledState;
            lastBlink = millis();

            if (ledState)
                nano->setRGB(255, 255, 0); // Yellow
            else
                nano->setRGB(0, 0, 0); // Off
        }
        break;

    case STATE_ALERT:
        // Fast blink red
        if (millis() - lastBlink > 250)
        {
            ledState = !ledState;
            lastBlink = millis();

            if (ledState)
                nano->setRGB(255, 0, 0); // Red
            else
                nano->setRGB(0, 0, 0); // Off
        }
        break;

    case STATE_NO_SIGNAL:
        nano->setRGB(0, 0, 0); // Off
        break;
    }
}
