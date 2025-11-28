/**
 * NotificationManager.cpp
 *
 * Implementation of notification management
 */

#include "NotificationManager.h"

NotificationManager::NotificationManager()
    : logCount(0), activeNotificationIndex(-1), latestNotificationIndex(-1)
{
    // Initialize all logs as inactive
    for (int i = 0; i < MAX_NOTIFICATION_LOGS; i++)
    {
        logs[i].active = false;
        logs[i].message[0] = '\0';
        logs[i].timestamp = 0;
        logs[i].type = NOTIF_WARNING;
    }
}

bool NotificationManager::validatePassword(const char* password)
{
    return strcmp(password, NOTIFICATION_PASSWORD) == 0;
}

uint8_t NotificationManager::calculateChecksum(const NotificationPacket &packet)
{
    uint8_t sum = 0;
    const uint8_t* data = (const uint8_t*)&packet;
    // Calculate checksum over all bytes except the checksum field itself
    size_t checksumOffset = offsetof(NotificationPacket, checksum);

    for (size_t i = 0; i < checksumOffset; i++)
    {
        sum ^= data[i];
    }

    return sum;
}

bool NotificationManager::validateChecksum(const NotificationPacket &packet)
{
    return packet.checksum == calculateChecksum(packet);
}

int NotificationManager::findDuplicateLog(const char* message)
{
    for (int i = 0; i < logCount; i++)
    {
        if (strcmp(logs[i].message, message) == 0)
        {
            return i;
        }
    }
    return -1;
}

bool NotificationManager::addNotification(const NotificationPacket &packet)
{
    // Validate password
    if (!validatePassword(packet.password))
    {
        Serial.println("  [NotifMgr] ❌ Invalid password");
        return false;
    }

    // Validate checksum
    if (!validateChecksum(packet))
    {
        Serial.println("  [NotifMgr] ❌ Invalid checksum");
        return false;
    }

    // Check for duplicate message
    int duplicateIndex = findDuplicateLog(packet.message);
    if (duplicateIndex >= 0)
    {
        Serial.println("  [NotifMgr] ⚠️  Duplicate message, updating existing log");
        // Update timestamp and type
        logs[duplicateIndex].timestamp = packet.timestamp;
        logs[duplicateIndex].type = (NotificationType)packet.notificationType;

        // Always update latest notification index (for display)
        latestNotificationIndex = duplicateIndex;

        // Priority-based activation for duplicates (for LED control)
        if (activeNotificationIndex >= 0 && activeNotificationIndex != duplicateIndex)
        {
            NotificationType currentActiveType = logs[activeNotificationIndex].type;
            NotificationType duplicateType = (NotificationType)packet.notificationType;

            // If current active is ALERT and duplicate is WARNING, don't override
            if (currentActiveType == NOTIF_ALERT && duplicateType == NOTIF_WARNING)
            {
                logs[duplicateIndex].active = false;
                Serial.println("  [NotifMgr] ℹ️  Active ALERT takes precedence - duplicate WARNING not activated");
            }
            else
            {
                // Dismiss previous active notification and activate duplicate
                logs[activeNotificationIndex].active = false;
                logs[duplicateIndex].active = true;
                activeNotificationIndex = duplicateIndex;
                Serial.println("  [NotifMgr] ℹ️  Duplicate activated, previous dismissed");
            }
        }
        else
        {
            // No other active notification or duplicate is already active
            logs[duplicateIndex].active = true;
            activeNotificationIndex = duplicateIndex;
        }

        return true;
    }

    // If we've reached max logs, remove the oldest inactive one
    if (logCount >= MAX_NOTIFICATION_LOGS)
    {
        // Find oldest inactive log
        int oldestIndex = -1;
        unsigned long oldestTime = ULONG_MAX;

        for (int i = 0; i < MAX_NOTIFICATION_LOGS; i++)
        {
            if (!logs[i].active && logs[i].timestamp < oldestTime)
            {
                oldestTime = logs[i].timestamp;
                oldestIndex = i;
            }
        }

        if (oldestIndex >= 0)
        {
            // Remove oldest inactive log by shifting
            for (int i = oldestIndex; i < logCount - 1; i++)
            {
                logs[i] = logs[i + 1];
            }
            logCount--;

            // Adjust active notification index if needed
            if (activeNotificationIndex > oldestIndex)
            {
                activeNotificationIndex--;
            }
            else if (activeNotificationIndex == oldestIndex)
            {
                activeNotificationIndex = -1;
            }
        }
        else
        {
            Serial.println("  [NotifMgr] ⚠️  Max logs reached, cannot add new notification");
            return false;
        }
    }

    // Add new notification
    NotificationLog newLog;
    newLog.type = (NotificationType)packet.notificationType;
    strncpy(newLog.message, packet.message, sizeof(newLog.message) - 1);
    newLog.message[sizeof(newLog.message) - 1] = '\0';  // Ensure null termination
    newLog.timestamp = packet.timestamp;  // Use packet timestamp (RTC time)

    // Priority-based active notification logic:
    // - ALERT (urgent) takes precedence over WARNING
    // - If there's already an active ALERT, don't let a WARNING override it
    // - Only dismiss previous if new notification is equal or higher priority
    bool shouldActivate = true;

    if (activeNotificationIndex >= 0)
    {
        NotificationType currentActiveType = logs[activeNotificationIndex].type;
        NotificationType newType = (NotificationType)packet.notificationType;

        // If current active is ALERT and new is WARNING, don't activate the new one
        if (currentActiveType == NOTIF_ALERT && newType == NOTIF_WARNING)
        {
            shouldActivate = false;
            newLog.active = false;
            Serial.println("  [NotifMgr] ℹ️  Active ALERT takes precedence - new WARNING added to log only");
        }
        else
        {
            // Dismiss previous active notification (same or lower priority)
            logs[activeNotificationIndex].active = false;
            newLog.active = true;
            Serial.println("  [NotifMgr] ℹ️  Dismissing previous notification for new one");
        }
    }
    else
    {
        // No active notification, activate this one
        newLog.active = true;
    }

    logs[logCount] = newLog;

    // Always update latest notification index (for display)
    latestNotificationIndex = logCount;

    // Update active notification index if should activate (for LED control)
    if (shouldActivate)
    {
        activeNotificationIndex = logCount;
    }

    logCount++;

    Serial.printf("  [NotifMgr] ✅ Notification added: [%s] %s (%d/%d logs)\n",
                  newLog.type == NOTIF_WARNING ? "WARNING" : "ALERT",
                  newLog.message,
                  logCount,
                  MAX_NOTIFICATION_LOGS);

    return true;
}

NotificationLog* NotificationManager::getActiveNotification()
{
    if (activeNotificationIndex >= 0 && activeNotificationIndex < logCount)
    {
        if (logs[activeNotificationIndex].active)
        {
            return &logs[activeNotificationIndex];
        }
    }
    return nullptr;
}

NotificationLog* NotificationManager::getLatestNotification()
{
    if (latestNotificationIndex >= 0 && latestNotificationIndex < logCount)
    {
        return &logs[latestNotificationIndex];
    }
    return nullptr;
}

void NotificationManager::dismissActiveNotification()
{
    if (activeNotificationIndex >= 0 && activeNotificationIndex < logCount)
    {
        logs[activeNotificationIndex].active = false;
        Serial.printf("  [NotifMgr] ℹ️  Notification dismissed: %s\n",
                      logs[activeNotificationIndex].message);
        activeNotificationIndex = -1;
    }
}

int NotificationManager::getAllLogs(NotificationLog* buffer, int maxCount)
{
    int copyCount = (logCount < maxCount) ? logCount : maxCount;

    for (int i = 0; i < copyCount; i++)
    {
        buffer[i] = logs[i];
    }

    return copyCount;
}
