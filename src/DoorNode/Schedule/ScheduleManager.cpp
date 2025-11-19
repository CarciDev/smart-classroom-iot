/**
 * ScheduleManager.cpp
 *
 * Implementation of schedule management
 */

#include "ScheduleManager.h"

ScheduleManager::ScheduleManager(NanoController *nano)
    : nano(nano), scheduleCount(0)
{
}

bool ScheduleManager::loadSchedule(const char *filename)
{
    // Mock schedule for testing (in production, load from SPIFFS/LittleFS)
    Serial.println("\n=== Loading Class Schedule ===");

    scheduleCount = 3;

    // Monday 9:00 AM - Software Engineering
    schedule[0].dayOfWeek = 1;
    schedule[0].hour = 9;
    schedule[0].minute = 0;
    schedule[0].duration = 90;
    strcpy(schedule[0].courseName, "SOEN 422 - Embedded Systems");
    strcpy(schedule[0].instructor, "Dr. Smith");

    // Monday 2:00 PM - Computer Networks
    schedule[1].dayOfWeek = 1;
    schedule[1].hour = 14;
    schedule[1].minute = 0;
    schedule[1].duration = 75;
    strcpy(schedule[1].courseName, "COMP 445 - Networks");
    strcpy(schedule[1].instructor, "Prof. Johnson");

    // Wednesday 10:30 AM - Database Systems
    schedule[2].dayOfWeek = 3;
    schedule[2].hour = 10;
    schedule[2].minute = 30;
    schedule[2].duration = 90;
    strcpy(schedule[2].courseName, "COMP 353 - Databases");
    strcpy(schedule[2].instructor, "Dr. Lee");

    Serial.println("  ⚠ Using mock schedule (file loading not implemented)");
    return true;
}

void ScheduleManager::getNextClass(char *buffer, size_t bufferSize)
{
    if (!nano || scheduleCount == 0)
    {
        strcpy(buffer, "No schedule loaded");
        return;
    }

    // Get time from Nano
    char timeStr[32];
    if (!nano->getTime(timeStr, sizeof(timeStr)))
    {
        strcpy(buffer, "Time unavailable");
        return;
    }

    int hour, minute, day;
    if (!parseNanoTime(timeStr, hour, minute, day))
    {
        strcpy(buffer, "Time parse error");
        return;
    }

    uint16_t currentMinutes = hour * 60 + minute;

    // Find next class (simplified - assumes Monday=1)
    ScheduleEntry *nextClass = nullptr;
    int minDiff = INT_MAX;

    for (int i = 0; i < scheduleCount; i++)
    {
        uint16_t classMinutes = schedule[i].hour * 60 + schedule[i].minute;
        int diff = classMinutes - currentMinutes;

        if (diff > 0 && diff < minDiff)
        {
            minDiff = diff;
            nextClass = &schedule[i];
        }
    }

    if (nextClass)
    {
        snprintf(buffer, bufferSize, "%s @ %02d:%02d",
                 nextClass->courseName, nextClass->hour, nextClass->minute);
    }
    else
    {
        strcpy(buffer, "No more classes today");
    }
}

bool ScheduleManager::isClassInSession()
{
    if (!nano || scheduleCount == 0)
        return false;

    char timeStr[32];
    if (!nano->getTime(timeStr, sizeof(timeStr)))
        return false;

    int hour, minute, day;
    if (!parseNanoTime(timeStr, hour, minute, day))
        return false;

    uint16_t currentMinutes = hour * 60 + minute;

    // Check if any class is in session
    for (int i = 0; i < scheduleCount; i++)
    {
        uint16_t classStart = schedule[i].hour * 60 + schedule[i].minute;
        uint16_t classEnd = classStart + schedule[i].duration;

        if (currentMinutes >= classStart && currentMinutes < classEnd)
        {
            return true;
        }
    }

    return false;
}

bool ScheduleManager::parseNanoTime(const char *timeStr, int &hour, int &minute, int &day)
{
    // Parse "YYYY-MM-DD HH:MM:SS"
    int year, month, dayOfMonth, second;

    if (sscanf(timeStr, "%d-%d-%d %d:%d:%d",
               &year, &month, &dayOfMonth, &hour, &minute, &second) == 6)
    {
        day = 1; // Simplified - assume Monday
        return true;
    }

    return false;
}
