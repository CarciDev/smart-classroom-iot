/**
 * PasswordManager.h
 *
 * Manages local door password with NVS persistence
 * Admin-only access for CRUD operations
 * Password constraints: exactly 6 digits (000000-999999)
 */

#ifndef PASSWORD_MANAGER_H
#define PASSWORD_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>

#define PASSWORD_LENGTH 6
#define DEFAULT_PASSWORD "123456"
#define NVS_NAMESPACE "door_security"
#define NVS_PASSWORD_KEY "door_pwd"

class PasswordManager
{
public:
    PasswordManager();
    ~PasswordManager();

    // Initialize and load password from NVS
    bool begin();

    // Reveal current password (admin-only, never publicly exposed)
    String revealPassword() const;

    // Replace password (admin-only)
    bool setPassword(const String &newPassword);

    // Validate password format (exactly 6 digits)
    bool isValidPassword(const String &password) const;

    // Check if using default password
    bool isDefaultPassword() const;

    // Reset to default password
    bool resetToDefault();

private:
    Preferences preferences;
    char currentPassword[PASSWORD_LENGTH + 1];

    // Load password from NVS
    bool loadFromNVS();

    // Save password to NVS
    bool saveToNVS();
};

#endif // PASSWORD_MANAGER_H
