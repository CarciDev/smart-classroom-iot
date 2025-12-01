/**
 * DoorNode.h (Refactored)
 *
 * Modular Door Node Controller - Main Orchestrator
 * Delegates functionality to specialized modules
 */

#ifndef DOOR_NODE_H
#define DOOR_NODE_H

#include <Arduino.h>
#include "../src/DoorNode/Hardware/HardwareManager.h"
#include "../src/DoorNode/Display/DisplayRenderer.h"
#include "../src/DoorNode/Auth/FingerprintAuth.h"
#include "../src/DoorNode/Web/WebServerManager.h"
#include "../src/DoorNode/Schedule/ScheduleManager.h"
#include "../src/DoorNode/Schedule/StateManager.h"
#include "../src/DoorNode/Core/LoRaComm.h"
#include "../src/DoorNode/Utils/ComfortCalculator.h"
#include "../src/DoorNode/Notifications/NotificationManager.h"
#include "../src/DoorNode/Security/PasswordManager.h"
#include "NanoController.h"

// ============================================
// FEATURE TOGGLES FOR DEBUGGING
// Comment out any module to disable it and find conflicts
// ============================================
#define ENABLE_EINK_DISPLAY    // E-Ink display (SPI: GPIO 4,12,13,14,15,35)
#define ENABLE_NANO_CONTROLLER // Arduino Nano (UART1: GPIO 21,22)
#define ENABLE_WIFI_WEB        // WiFi & Web Server
#define ENABLE_SCHEDULER       // Schedule Manager
// #define ENABLE_LORA is set via platformio.ini build flag (-D ENABLE_LORA)
// FINGERPRINT is ALWAYS enabled (UART2: GPIO 0,23) - this is what we're testing!

// Configuration
#define ROOM_ID "H967"
#define DEFAULT_PIN "123456"
#define MAX_OCCUPANCY 20
#define PASSWORD_DISPLAY_DURATION 30000
#define DISPLAY_UPDATE_INTERVAL 45000
#define OCCUPANCY_DISPLAY_REFRESH_INTERVAL 30000 // Wait 30s between occupancy refreshes
#define LORA_CHECK_INTERVAL 5000

class DoorNode
{
public:
    DoorNode();
    ~DoorNode();

    // Initialization
    bool begin();

    // Main update loop
    void update();

    // Display control
    void showPassword(const char *password, uint32_t durationMs);
    void showStatus();
    void togglePasswordMode(bool visible);

    // Web interface accessors
    bool isPasswordVisible() const { return passwordVisible; }
    uint16_t getCurrentOccupancy() const { return currentOccupancy; }
    uint8_t getComfortScore() const;
    String getComfortLevel() const;
    float getTemperature() const { return temperature; }
    float getHumidity() const { return humidity; }
    uint32_t getDataAge() const { return millis() - lastPacketTime; }
    bool isDoorOpen() const;
    void getNextClass(char *buffer, size_t bufferSize) const;
    RoomState getRoomState() const;

    // Fingerprint management proxies
    bool enrollFingerprint(uint8_t id, String username = "");
    bool deleteFingerprint(uint8_t id);
    bool deleteAllFingerprints();
    String listFingerprints();
    uint8_t getNextAvailableFingerprintId();

    // Notification management
    NotificationManager *getNotificationManager() { return notificationManager; }
    void dismissActiveNotification();

    // Password management (admin-only)
    PasswordManager *getPasswordManager() { return passwordManager; }

    // Schedule management
    void forceScheduleRefresh();

    LoRaComm *getLoRa() { return loraComm; }

private:
    // Hardware modules
    HardwareManager *hardware;
    DisplayRenderer *displayRenderer;
    FingerprintAuth *fingerAuth;
    WebServerManager *webServer;
    ScheduleManager *scheduler;
    StateManager *stateManager;
    LoRaComm *loraComm;
    NotificationManager *notificationManager;
    PasswordManager *passwordManager;

    // Nano controller
    HardwareSerial *nanoSerial;
    NanoController *nano;
    bool nanoAvailable;

    // Display state
    DisplayMode displayMode;
    bool passwordVisible;
    char currentPassword[32];
    uint32_t passwordTimeRemaining;
    unsigned long passwordDisplayTime;
    unsigned long lastDisplayUpdate;
    bool pendingOccupancyUpdate;
    unsigned long lastOccupancyDisplayRefresh;

    // Room data
    RoomState currentRoomState;
    uint8_t currentOccupancy;
    uint8_t comfortScore;
    String comfortLevel;
    float temperature;
    float humidity;
    unsigned long lastPacketTime;
    unsigned long lastLoRaCheck;

    // Update methods
    void updateDisplay();
    void checkPasswordTimeout();
    void checkPeriodicDisplayUpdate();
    void checkLoRaMessages();
    void checkLoRaNotifications();
    void checkLoRaOccupancy();

    // Authentication callback
    static void onFingerprintAuth(bool success, uint8_t id, uint8_t confidence);
    static DoorNode *instance;
};

#endif // DOOR_NODE_H
