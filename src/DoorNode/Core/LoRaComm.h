/**
 * LoRaComm.h
 *
 * LoRa communication handler (stub for future implementation)
 */

#ifndef LORA_COMM_H
#define LORA_COMM_H

#include <Arduino.h>
#include "../Utils/PacketValidator.h"
#include "../../../include/CommonTypes.h"

#ifdef ENABLE_LORA
#include <RadioLib.h>
#endif

// LoRa Pin Definitions (TTGO LoRa32 v1.6.1)
#define LORA_CS 18
#define LORA_DIO0 26
#define LORA_RST 23 // LORA_RST on TTGO board
#define LORA_DIO1 33

// LoRa Configuration (must match WeatherStation)
#define LORA_FREQUENCY 915.0 // MHz (US frequency)
#define LORA_BANDWIDTH 125.0
#define LORA_SPREADING_FACTOR 9
#define LORA_CODING_RATE 7
#define LORA_SYNC_WORD 0x12
#define LORA_TX_POWER 17 // dBm

class LoRaComm
{
public:
    LoRaComm();
    ~LoRaComm();

    // Initialize LoRa radio
    bool begin();

    // Check for incoming messages (non-blocking)
    bool checkMessages(WeatherPacket &packet);

    // Send packet (currently unused - one-way communication)
    bool sendPacket(const WeatherPacket &packet);

    // Check if LoRa is initialized and working
    bool isReady() const { return loraReady; }

    // Interrupt flag (set by ISR)
    static volatile bool packetReceived;

private:
#ifdef ENABLE_LORA
    SX1276 *radio;
    Module *loraModule;
#endif
    bool loraReady;
    unsigned long lastReceiveAttempt;
    uint32_t packetCount;
    uint32_t errorCount;
};

#endif // LORA_COMM_H
