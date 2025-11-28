/**
 * ScheduleManager.cpp
 *
 * Implementation of schedule management
 */

#include "ScheduleManager.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFi.h>

ScheduleManager::ScheduleManager(NanoController *nano)
    : nano(nano), scheduleCount(0), lastFetchTime(0)
{
}

bool ScheduleManager::loadSchedule(const char *filename)
{
    Serial.println("\n=== Loading Class Schedule from Firebase ===");

    // Fetch schedule from Firebase if WiFi is connected
    if (WiFi.status() == WL_CONNECTED)
    {
        if (fetchScheduleFromFirebase())
        {
            Serial.printf("✓ Loaded %d schedule entries from Firebase\n", scheduleCount);
            lastFetchTime = millis();
            return true;
        }
        else
        {
            Serial.println("⚠ Failed to fetch from Firebase, using fallback schedule");
        }
    }
    else
    {
        Serial.println("⚠ WiFi not connected, using fallback schedule");
    }

    // Fallback to mock schedule if Firebase fetch fails
    loadFallbackSchedule();
    return true;
}

bool ScheduleManager::fetchScheduleFromFirebase()
{
    HTTPClient http;
    const char *firebaseURL = "https://us-central1-smartdoor-system.cloudfunctions.net/getSchedule";

    http.begin(firebaseURL);
    http.setTimeout(5000); // 5 second timeout

    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK)
    {
        String payload = http.getString();
        http.end();

        // Parse JSON response
        DynamicJsonDocument doc(4096); // Allocate enough space for schedule
        DeserializationError error = deserializeJson(doc, payload);

        if (error)
        {
            Serial.print("❌ JSON parse error: ");
            Serial.println(error.c_str());
            return false;
        }

        // Check if schedule exists
        if (!doc.containsKey("schedule") || !doc["schedule"].containsKey("entries"))
        {
            Serial.println("⚠ No schedule found in Firebase");
            scheduleCount = 0;
            return true; // Not an error, just no schedule
        }

        JsonArray entries = doc["schedule"]["entries"].as<JsonArray>();
        scheduleCount = 0;

        for (JsonObject entry : entries)
        {
            if (scheduleCount >= MAX_SCHEDULE_ENTRIES)
            {
                Serial.println("⚠ Schedule exceeds MAX_SCHEDULE_ENTRIES");
                break;
            }

            schedule[scheduleCount].dayOfWeek = entry["dayOfWeek"] | 0;
            schedule[scheduleCount].hour = entry["hour"] | 0;
            schedule[scheduleCount].minute = entry["minute"] | 0;
            schedule[scheduleCount].duration = entry["duration"] | 0;

            const char *courseName = entry["courseName"] | "Unknown Course";
            const char *instructor = entry["instructor"] | "Unknown Instructor";

            strncpy(schedule[scheduleCount].courseName, courseName, 31);
            schedule[scheduleCount].courseName[31] = '\0';

            strncpy(schedule[scheduleCount].instructor, instructor, 31);
            schedule[scheduleCount].instructor[31] = '\0';

            scheduleCount++;
        }

        return true;
    }
    else
    {
        Serial.printf("❌ HTTP error: %d\n", httpCode);
        http.end();
        return false;
    }
}

void ScheduleManager::loadFallbackSchedule()
{
    Serial.println("  Loading fallback schedule...");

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

    Serial.println("  ✓ Fallback schedule loaded");
}

void ScheduleManager::refreshSchedule()
{
    // Refresh schedule every 5 minutes
    if (millis() - lastFetchTime > 300000)
    {
        Serial.println("🔄 Refreshing schedule from Firebase...");
        loadSchedule(nullptr);
    }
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

    // Find next class (check same day first, then future days)
    ScheduleEntry *nextClass = nullptr;
    int minDiff = INT_MAX;

    for (int i = 0; i < scheduleCount; i++)
    {
        // Only check classes on the same day of week
        if (schedule[i].dayOfWeek != day)
            continue;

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
        // Check if day matches (schedule uses 1=Mon, 7=Sun)
        if (schedule[i].dayOfWeek != day)
            continue;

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
        // Calculate day of week using Zeller's congruence
        // Adjust month (Jan=13, Feb=14 of previous year for algorithm)
        int m = month;
        int y = year;
        if (month < 3)
        {
            m += 12;
            y -= 1;
        }

        // Zeller's formula
        int K = y % 100;             // Year of century
        int J = y / 100;             // Zero-based century
        int h = (dayOfMonth + (13 * (m + 1)) / 5 + K + K / 4 + J / 4 - 2 * J) % 7;

        // Convert from Zeller's (0=Sat, 1=Sun, 2=Mon...) to our format (1=Mon, 7=Sun)
        day = ((h + 5) % 7) + 1;

        return true;
    }

    return false;
}
