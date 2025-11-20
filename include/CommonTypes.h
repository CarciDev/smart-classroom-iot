/**
 * CommonTypes.h
 *
 * Shared type definitions for Door Node system
 * Prevents circular dependencies and redefinition errors
 */

#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <Arduino.h>

// LoRa Packet Types
#define PKT_TYPE_STATUS 0 // Regular status update
#define PKT_TYPE_ALERT 1  // Alert condition
#define PKT_TYPE_RATING 2 // User rating

// Weather Station Packet (shared between WeatherStation and DoorNode)
struct WeatherPacket
{
    uint8_t nodeId;     // 1=Weather Station, 2=DoorNode
    uint8_t packetType; // PKT_TYPE_* constants
    float temperature;
    float humidity;
    uint16_t noiseLevel;
    uint8_t motionCount;
    uint8_t comfortScore;
    uint8_t fanStatus; // 0=OFF, 1=ON (uint8_t instead of bool for consistent size)
    uint32_t timestamp;
    uint8_t checksum;
} __attribute__((packed));

// Class Schedule Entry
struct ScheduleEntry
{
    uint8_t dayOfWeek; // 1=Monday, 7=Sunday
    uint8_t hour;      // 0-23
    uint8_t minute;    // 0-59
    uint8_t duration;  // Duration in minutes
    char courseName[32];
    char instructor[32];
};

// Display State
enum DisplayMode
{
    MODE_PASSWORD,
    MODE_STATUS
};

// Room State (based on received data)
enum RoomState
{
    STATE_AVAILABLE,  // Blue LED - Room vacant, comfortable
    STATE_IN_SESSION, // Purple LED - Class in progress
    STATE_WARNING,    // Yellow LED - Uncomfortable conditions
    STATE_ALERT,      // Red/Orange flashing - Alert condition
    STATE_NO_SIGNAL   // No data received
};

#endif // COMMON_TYPES_H
