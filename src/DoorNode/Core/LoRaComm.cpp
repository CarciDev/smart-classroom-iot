/**
 * LoRaComm.cpp
 *
 * Implementation of LoRa communication (stub)
 */

#include "LoRaComm.h"

LoRaComm::LoRaComm()
{
}

bool LoRaComm::begin()
{
    Serial.println("\n=== LoRa Radio ===");
    Serial.println("  ⚠ LoRa disabled (enable with #define ENABLE_LORA)");
    return false;
}

bool LoRaComm::checkMessages(WeatherPacket &packet)
{
    // #ifdef ENABLE_LORA
    //   int state = radio->receive(buffer, sizeof(WeatherPacket));
    //   if (state == RADIOLIB_ERR_NONE) {
    //     memcpy(&packet, buffer, sizeof(WeatherPacket));
    //     return PacketValidator::validatePacket(packet);
    //   }
    // #endif
    return false;
}

bool LoRaComm::sendPacket(const WeatherPacket &packet)
{
    // #ifdef ENABLE_LORA
    //   return radio->transmit((uint8_t*)&packet, sizeof(WeatherPacket)) == RADIOLIB_ERR_NONE;
    // #endif
    return false;
}
