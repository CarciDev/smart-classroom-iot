/**
 * ScheduleManager.h
 *
 * Manages class schedule data and queries
 */

#ifndef SCHEDULE_MANAGER_H
#define SCHEDULE_MANAGER_H

#include <Arduino.h>
#include "NanoController.h"
#include "../../../include/CommonTypes.h"

#define MAX_SCHEDULE_ENTRIES 10

class ScheduleManager
{
public:
    ScheduleManager(NanoController *nano);

    // Load schedule from Firebase or fallback
    bool loadSchedule(const char *filename);

    // Get next scheduled class
    void getNextClass(char *buffer, size_t bufferSize);

    // Check if class is currently in session
    bool isClassInSession();

    // Get schedule count
    int getScheduleCount() const { return scheduleCount; }

    // Refresh schedule from Firebase (call periodically)
    void refreshSchedule();

private:
    NanoController *nano;
    ScheduleEntry schedule[MAX_SCHEDULE_ENTRIES];
    uint8_t scheduleCount;
    unsigned long lastFetchTime;

    // Fetch schedule from Firebase
    bool fetchScheduleFromFirebase();

    // Load fallback schedule if Firebase fails
    void loadFallbackSchedule();

    // Helper to parse time from Nano
    bool parseNanoTime(const char *timeStr, int &hour, int &minute, int &day);
};

#endif // SCHEDULE_MANAGER_H
