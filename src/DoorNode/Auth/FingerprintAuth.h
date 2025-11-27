/**
 * FingerprintAuth.h
 *
 * R503 fingerprint sensor authentication management
 */

#ifndef FINGERPRINT_AUTH_H
#define FINGERPRINT_AUTH_H

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include <map>
#include "NanoController.h"

// Fingerprint sensor pins
#define FINGERPRINT_RX 39
#define FINGERPRINT_TX 0
#define FINGERPRINT_WAKEUP 34

// Configuration
#define FINGERPRINT_TIMEOUT_MS 5000
#define FINGERPRINT_MIN_CONFIDENCE 50
#define MAX_FINGERPRINTS 127

class FingerprintAuth
{
public:
    FingerprintAuth(NanoController *nano);
    ~FingerprintAuth();

    // Initialize fingerprint sensor
    bool begin();

    // Non-blocking fingerprint check (call continuously in loop)
    void checkFingerprint(bool passwordVisible);

    // Enrollment and management
    bool enrollFingerprint(uint8_t id, String username = "");
    bool deleteFingerprint(uint8_t id);
    bool deleteAllFingerprints();
    String listFingerprints();
    uint8_t getNextAvailableId();

    // Authentication result callback
    void setAuthCallback(void (*callback)(bool success, uint8_t id, uint8_t confidence));

    // Check if sensor is available
    bool isAvailable() const { return finger != nullptr; }

    // Get sensor pointer for direct access
    Adafruit_Fingerprint *getSensor() { return finger; }

    // Interrupt handling
    static volatile bool fingerDetected;
    static void IRAM_ATTR isrFingerTouch();

private:
    Adafruit_Fingerprint *finger;
    HardwareSerial *fpSerial; // Member to manage serial connection
    NanoController *nano;
    bool checkInProgress;
    unsigned long lastReconnectAttempt; // For auto-recovery
    void (*authCallback)(bool success, uint8_t id, uint8_t confidence);

    // Name storage
    std::map<uint8_t, String> fingerprintNames;
    void loadFingerprintNames();
    void saveFingerprintNames();
    String getFingerprintName(uint8_t id);

    // Helper for audio feedback
    void playAuthSound(bool success);
};

#endif // FINGERPRINT_AUTH_H
