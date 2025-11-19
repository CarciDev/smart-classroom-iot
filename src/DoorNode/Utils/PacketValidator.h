/**
 * PacketValidator.h
 *
 * LoRa packet validation and checksum utilities
 */

#ifndef PACKET_VALIDATOR_H
#define PACKET_VALIDATOR_H

#include <Arduino.h>
#include "../../../include/CommonTypes.h"

class PacketValidator
{
public:
    // Calculate XOR checksum for packet
    static uint8_t calculateChecksum(const WeatherPacket &packet);

    // Validate packet checksum
    static bool validatePacket(const WeatherPacket &packet);
};

#endif // PACKET_VALIDATOR_H
