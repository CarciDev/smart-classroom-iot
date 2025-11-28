/**
 * StateManager.h
 *
 * Manages room state determination and LED status control
 */

#ifndef STATE_MANAGER_H
#define STATE_MANAGER_H

#include <Arduino.h>
#include "NanoController.h"
#include "ScheduleManager.h"
#include "../../../include/CommonTypes.h"

class StateManager
{
public:
    StateManager(NanoController *nano, ScheduleManager *scheduler);

    // Determine current room state based on all factors
    RoomState determineRoomState(uint8_t occupancy,
                                 unsigned long lastPacketTime);

    // Set LED with specific mode and color
    void setLED(LEDMode mode, uint8_t r, uint8_t g, uint8_t b);

    // Update LED (call in loop to handle blinking patterns)
    void updateLED();

    // Update LED based on room state and optional notification override
    void updateStatusLED(RoomState state, NotificationLog* activeNotification = nullptr);

private:
    NanoController *nano;
    ScheduleManager *scheduler;

    // LED state tracking
    LEDMode currentMode;
    uint8_t targetR, targetG, targetB;
    unsigned long lastBlink;
    bool ledState;
    int flashCycle;  // For multi-color flash patterns

    static const unsigned long PACKET_TIMEOUT = 300000; // 5 minutes

    // Blinking intervals (milliseconds)
    unsigned long getBlinkInterval() const;

    // Helper for notification LED patterns
    void updateNotificationLED(NotificationType type);
};

#endif // STATE_MANAGER_H
