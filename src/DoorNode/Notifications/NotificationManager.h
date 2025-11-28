/**
 * NotificationManager.h
 *
 * Manages LoRa notification storage and retrieval
 * Maximum 20 unique notification logs stored in memory
 */

#ifndef NOTIFICATION_MANAGER_H
#define NOTIFICATION_MANAGER_H

#include <Arduino.h>
#include "../../../include/CommonTypes.h"

#define MAX_NOTIFICATION_LOGS 20
#define NOTIFICATION_PASSWORD "secret123"  // Basic password for authentication

class NotificationManager
{
public:
    NotificationManager();

    // Add a new notification (returns false if password invalid)
    bool addNotification(const NotificationPacket &packet);

    // Get currently active notification for LED control (nullptr if none)
    NotificationLog* getActiveNotification();

    // Get latest notification for display (nullptr if none)
    NotificationLog* getLatestNotification();

    // Dismiss active notification (called when admin uses fingerprint)
    void dismissActiveNotification();

    // Get all logs for admin dashboard
    int getAllLogs(NotificationLog* buffer, int maxCount);

    // Get log count
    int getLogCount() const { return logCount; }

private:
    NotificationLog logs[MAX_NOTIFICATION_LOGS];
    int logCount;
    int activeNotificationIndex;  // For LED control (priority-based)
    int latestNotificationIndex;  // For display (always newest)

    // Validate notification packet
    bool validatePassword(const char* password);
    bool validateChecksum(const NotificationPacket &packet);
    uint8_t calculateChecksum(const NotificationPacket &packet);

    // Find if message already exists in logs
    int findDuplicateLog(const char* message);
};

#endif // NOTIFICATION_MANAGER_H
