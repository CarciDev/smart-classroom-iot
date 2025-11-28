#ifndef LORA_COMM_H
#define LORA_COMM_H

#include <Arduino.h>
#include "../Utils/PacketValidator.h"
#include "../../../include/CommonTypes.h"
#include <RadioLib.h>

// --- HARDWARE CONFIGURATION (TTGO LoRa32 v1.6.1) ---
#define LORA_CS 18
#define LORA_DIO0 26
#define LORA_DIO1 33

// Fix LORA_RST redefinition warning cleanly
#ifdef LORA_RST
#undef LORA_RST
#endif
#define LORA_RST 23

// --- TTN KEYS (DEVICE ...9D) ---
// JoinEUI (AppEUI) - All zeros
#define TTN_JOIN_EUI 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00

// DevEUI: 70B3D57ED007459D
#define TTN_DEV_EUI 0x70, 0xB3, 0xD5, 0x7E, 0xD0, 0x07, 0x45, 0x9D

// AppKey: 0660D27005FA2A215A4A5E457AA02C2B
#define TTN_APP_KEY 0x06, 0x60, 0xD2, 0x70, 0x05, 0xFA, 0x2A, 0x21, 0x5A, 0x4A, 0x5E, 0x45, 0x7A, 0xA0, 0x2C, 0x2B

enum RadioMode
{
    MODE_WEATHER_P2P, // Listening for weather station
    MODE_LORAWAN      // Sending to TTN
};

class LoRaComm
{
public:
    LoRaComm();
    ~LoRaComm();

    bool begin();
    void update();

    // Weather Station (P2P)
    bool checkMessages(WeatherPacket &packet);

    // Notification System (P2P)
    bool checkNotifications(NotificationPacket &packet);

    // Desk Occupancy (P2P)
    bool checkOccupancy(OccupancyPacket &packet);

    // Authentication (LoRaWAN)
    void requestAuth(String username, String password);
    int getAuthStatus(); // 0=Pending, 1=Success, 2=Failed
    int getAuthRole();   // 0=None, 1=Student, 2=Admin
    bool isReady() { return loraReady; }

private:
    SX1276 *radio;
    Module *loraModule;
    LoRaWANNode *node;

    RadioMode currentMode;
    bool loraReady;
    bool authPending;
    int authResult;
    int authRole;  // Store the role from downlink: 0=None, 1=Student, 2=Admin

    String pendingUser;
    String pendingPass;

    void setupP2P();

    // Keys stored as members
    uint64_t joinEUI;
    uint64_t devEUI;
    uint8_t appKey[16] = {TTN_APP_KEY};
    uint8_t nwkKey[16] = {TTN_APP_KEY};
};

#endif