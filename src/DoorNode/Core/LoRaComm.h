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

class LoRaComm
{
public:
    LoRaComm();

    // Initialize LoRa radio (stub)
    bool begin();

    // Check for incoming messages (stub)
    bool checkMessages(WeatherPacket &packet);

    // Send packet (stub)
    bool sendPacket(const WeatherPacket &packet);

private:
    // SX1276* radio; // Enable when LoRa ready
};

#endif // LORA_COMM_H
