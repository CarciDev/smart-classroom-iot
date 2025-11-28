/**
 * PasswordManager.cpp
 *
 * Implementation of local door password management
 */

#include "PasswordManager.h"

PasswordManager::PasswordManager()
{
    memset(currentPassword, 0, sizeof(currentPassword));
}

PasswordManager::~PasswordManager()
{
    preferences.end();
}

bool PasswordManager::begin()
{
    Serial.println("\n=== Password Manager Init ===");

    // Try to load existing password from NVS
    if (loadFromNVS())
    {
        Serial.printf("  ✓ Loaded password from NVS: %s\n", currentPassword);
        return true;
    }

    // No stored password - initialize with default
    Serial.println("  ⚠ No stored password found - using default");
    strncpy(currentPassword, DEFAULT_PASSWORD, PASSWORD_LENGTH);
    currentPassword[PASSWORD_LENGTH] = '\0';

    // Save default to NVS
    if (saveToNVS())
    {
        Serial.printf("  ✓ Default password saved: %s\n", currentPassword);
        return true;
    }

    Serial.println("  ✗ Failed to save default password");
    return false;
}

String PasswordManager::revealPassword() const
{
    return String(currentPassword);
}

bool PasswordManager::setPassword(const String &newPassword)
{
    // Validate format
    if (!isValidPassword(newPassword))
    {
        Serial.printf("  ✗ Invalid password format: %s\n", newPassword.c_str());
        return false;
    }

    // Update in memory
    strncpy(currentPassword, newPassword.c_str(), PASSWORD_LENGTH);
    currentPassword[PASSWORD_LENGTH] = '\0';

    // Persist to NVS
    if (saveToNVS())
    {
        Serial.printf("  ✓ Password updated: %s\n", currentPassword);
        return true;
    }

    Serial.println("  ✗ Failed to save password to NVS");
    return false;
}

bool PasswordManager::isValidPassword(const String &password) const
{
    // Must be exactly 6 characters
    if (password.length() != PASSWORD_LENGTH)
    {
        return false;
    }

    // All characters must be digits
    for (size_t i = 0; i < password.length(); i++)
    {
        if (!isdigit(password.charAt(i)))
        {
            return false;
        }
    }

    return true;
}

bool PasswordManager::isDefaultPassword() const
{
    return strcmp(currentPassword, DEFAULT_PASSWORD) == 0;
}

bool PasswordManager::resetToDefault()
{
    return setPassword(DEFAULT_PASSWORD);
}

bool PasswordManager::loadFromNVS()
{
    if (!preferences.begin(NVS_NAMESPACE, true)) // true = read-only
    {
        Serial.println("  ✗ Failed to open NVS in read mode");
        return false;
    }

    String storedPassword = preferences.getString(NVS_PASSWORD_KEY, "");
    preferences.end();

    // Check if password exists and is valid
    if (storedPassword.length() == 0 || !isValidPassword(storedPassword))
    {
        return false;
    }

    strncpy(currentPassword, storedPassword.c_str(), PASSWORD_LENGTH);
    currentPassword[PASSWORD_LENGTH] = '\0';
    return true;
}

bool PasswordManager::saveToNVS()
{
    if (!preferences.begin(NVS_NAMESPACE, false)) // false = read-write
    {
        Serial.println("  ✗ Failed to open NVS in write mode");
        return false;
    }

    size_t written = preferences.putString(NVS_PASSWORD_KEY, currentPassword);
    preferences.end();

    return written > 0;
}
