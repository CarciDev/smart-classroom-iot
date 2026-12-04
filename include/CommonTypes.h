/**
 * CommonTypes.h
 *
 * Shared type definitions for Door Node system
 * Prevents circular dependencies and redefinition errors
 */

#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <Arduino.h>
#include <stddef.h>

// LoRa Packet Types
#define PKT_TYPE_STATUS 0    // Regular status update
#define PKT_TYPE_ALERT 1     // Alert condition
#define PKT_TYPE_RATING 2    // User rating
#define PKT_TYPE_OCCUPANCY 3 // Desk occupancy status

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
    STATE_AVAILABLE,  // Room vacant
    STATE_IN_SESSION, // Class in progress
    STATE_OCCUPIED,   // Room occupied
    STATE_NO_SIGNAL   // No data received
};

// LED Mode - General purpose LED control (not tied to comfort)
enum LEDMode
{
    LED_OFF,           // LED off
    LED_SOLID,         // Solid color
    LED_BLINK_SLOW,    // Slow blink (1 second interval)
    LED_BLINK_FAST,    // Fast blink (250ms interval)
    LED_BLINK_MEDIUM,  // Medium blink (500ms interval)
    LED_FLASH_MULTI    // Multi-color flash (for alerts)
};

// Notification Types for LoRa notifications
enum NotificationType
{
    NOTIF_WARNING = 0, // Yellow LED
    NOTIF_ALERT = 1    // Flashing Red/Orange/White
};

// Notification Packet (sent from external LoRa devices)
struct NotificationPacket
{
    uint8_t packetType;         // Must be PKT_TYPE_ALERT (1)
    uint8_t notificationType;   // NotificationType enum
    char password[16];          // Authentication password
    char message[64];           // Notification message
    uint32_t timestamp;         // Timestamp
    uint8_t checksum;           // Packet validation
} __attribute__((packed));

// Notification Log Entry (stored in memory)
struct NotificationLog
{
    NotificationType type;
    char message[64];
    unsigned long timestamp;
    bool active;  // Whether notification is currently displayed
};

// Occupancy Packet (sent from Desk Nodes to Door Node)
struct OccupancyPacket
{
    uint8_t packetType;      // Must be PKT_TYPE_OCCUPANCY (3)
    uint8_t deskId;          // Unique desk identifier (1-255)
    uint8_t occupied;        // 0=empty, 1=occupied
    float distance;          // Current distance reading (cm)
    uint8_t ergonomicState;  // 0=empty, 1=too close, 2=optimal, 3=too far
    uint32_t timestamp;      // Timestamp
    uint8_t checksum;        // Packet validation
} __attribute__((packed));

// XOR of every byte before a packet's `checksum` field. All nodes share this
// one definition, so senders and receivers always agree on the algorithm.
template <typename Packet>
inline uint8_t packetChecksum(const Packet &packet)
{
    const uint8_t *data = reinterpret_cast<const uint8_t *>(&packet);
    uint8_t sum = 0;
    for (size_t i = 0; i < offsetof(Packet, checksum); i++)
    {
        sum ^= data[i];
    }
    return sum;
}

template <typename Packet>
inline bool packetChecksumValid(const Packet &packet)
{
    return packet.checksum == packetChecksum(packet);
}

#endif // COMMON_TYPES_H
