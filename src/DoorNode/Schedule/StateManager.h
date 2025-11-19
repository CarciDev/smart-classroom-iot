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
                                 uint8_t comfortScore,
                                 unsigned long lastPacketTime);

    // Update RGB LED based on state
    void updateStatusLED(RoomState state);

private:
    NanoController *nano;
    ScheduleManager *scheduler;
    unsigned long lastBlink;
    bool ledState;

    static const unsigned long PACKET_TIMEOUT = 300000; // 5 minutes
};

#endif // STATE_MANAGER_H
