/**
 * PacketValidator.cpp
 *
 * Implementation of packet validation
 */

#include "PacketValidator.h"

uint8_t PacketValidator::calculateChecksum(const WeatherPacket &packet)
{
    uint8_t checksum = 0;
    const uint8_t *data = (const uint8_t *)&packet;
    size_t size = sizeof(WeatherPacket) - 1; // Exclude checksum field

    for (size_t i = 0; i < size; i++)
    {
        checksum ^= data[i];
    }

    return checksum;
}

bool PacketValidator::validatePacket(const WeatherPacket &packet)
{
    return packet.checksum == calculateChecksum(packet);
}
