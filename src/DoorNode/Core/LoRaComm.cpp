/**
 * LoRaComm.cpp
 *
 * Implementation of LoRa communication with WeatherStation
 * Receives aggregated environmental data via LoRa (915 MHz)
 */

#include "LoRaComm.h"

// Volatile flag for interrupt
volatile bool LoRaComm::packetReceived = false;

// Interrupt handler
void IRAM_ATTR setFlag(void)
{
    LoRaComm::packetReceived = true;
    // Debug: Confirm interrupt fired
    static uint32_t interruptCount = 0;
    interruptCount++;
}

void printPacketHex(const WeatherPacket &packet, const char *label)
{
    const uint8_t *data = (const uint8_t *)&packet;
    Serial.printf("%s (20 bytes): ", label);
    for (size_t i = 0; i < sizeof(WeatherPacket); i++)
    {
        Serial.printf("%02X ", data[i]);
        if (i == 9)
            Serial.print(" | "); // Visual separator at halfway
    }
    Serial.println();

    // Detailed field breakdown
    Serial.printf("  Fields: nodeId=%d, type=%d, temp=%.1f, hum=%.1f, noise=%d, motion=%d, comfort=%d, fan=%d, time=%lu, check=0x%02X\n",
                  packet.nodeId, packet.packetType, packet.temperature, packet.humidity,
                  packet.noiseLevel, packet.motionCount, packet.comfortScore,
                  packet.fanStatus, packet.timestamp, packet.checksum);
}

LoRaComm::LoRaComm()
    : loraReady(false),
      lastReceiveAttempt(0),
      packetCount(0),
      errorCount(0)
{
#ifdef ENABLE_LORA
    radio = nullptr;
    loraModule = nullptr;
#endif
}

LoRaComm::~LoRaComm()
{
#ifdef ENABLE_LORA
    if (radio)
        delete radio;
    if (loraModule)
        delete loraModule;
#endif
}

bool LoRaComm::begin()
{
#ifdef ENABLE_LORA
    // Create LoRa module
    loraModule = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);
    radio = new SX1276(loraModule);

    // Initialize radio
    int state = radio->begin(LORA_FREQUENCY, LORA_BANDWIDTH,
                             LORA_SPREADING_FACTOR, LORA_CODING_RATE,
                             LORA_SYNC_WORD, LORA_TX_POWER);

    if (state == RADIOLIB_ERR_NONE)
    {
        // Set up interrupt on DIO0 (fired when packet is received)
        radio->setDio0Action(setFlag, RISING);

        // Start non-blocking receive mode
        state = radio->startReceive();
        if (state == RADIOLIB_ERR_NONE)
        {
            packetReceived = false;
            loraReady = true;
            return true;
        }
        else
        {
            Serial.printf("✗ LoRa: Failed to start receive mode, code: %d\n", state);
            loraReady = false;
            return false;
        }
    }
    else
    {
        Serial.printf("✗ LoRa initialization failed, code: %d\n", state);
        loraReady = false;
        return false;
    }
#else
    loraReady = false;
    return false;
#endif
}

bool LoRaComm::checkMessages(WeatherPacket &packet)
{
#ifdef ENABLE_LORA
    if (!loraReady || !radio)
        return false;

    // Check if interrupt flag is set (packet received)
    if (!packetReceived)
    {
        return false;
    }

    Serial.println("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    Serial.println("🔔 INTERRUPT TRIGGERED - Packet received!");
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

    // Reset flag
    packetReceived = false;

    // Read the packet
    int state = radio->readData((uint8_t *)&packet, sizeof(WeatherPacket));

    Serial.printf("📥 readData() returned: %d\n", state);
    Serial.printf("📊 Expected size: %d bytes\n", sizeof(WeatherPacket));
    Serial.printf("📡 RSSI: %.1f dBm\n", radio->getRSSI());
    Serial.printf("📶 SNR: %.1f dB\n", radio->getSNR());
    Serial.printf("⚡ Frequency Error: %.2f Hz\n", radio->getFrequencyError());

    // Restart receive for next packet
    int restartState = radio->startReceive();
    Serial.printf("🔄 Restart receive: %d\n", restartState);

    if (state != RADIOLIB_ERR_NONE)
    {
        // Read error
        errorCount++;
        Serial.printf("❌ READ ERROR #%lu: Code %d\n", errorCount, state);
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
        return false;
    }

    // Show raw packet data
    Serial.println("\n📦 Raw Packet Data:");
    const uint8_t *raw = (const uint8_t *)&packet;
    for (int i = 0; i < sizeof(WeatherPacket); i++)
    {
        Serial.printf("%02X ", raw[i]);
        if ((i + 1) % 10 == 0)
            Serial.print("| ");
    }
    Serial.println();

    // Packet received successfully - validate it
    Serial.println("\n🔍 Validating packet...");
    Serial.printf("  Node ID: %d (expected: 1)\n", packet.nodeId);
    Serial.printf("  Packet Type: %d (expected: 0=STATUS)\n", packet.packetType);
    Serial.printf("  Temperature: %.1f°C\n", packet.temperature);
    Serial.printf("  Humidity: %.1f%%\n", packet.humidity);
    Serial.printf("  Noise: %d\n", packet.noiseLevel);
    Serial.printf("  Motion: %d\n", packet.motionCount);
    Serial.printf("  Comfort: %d\n", packet.comfortScore);
    Serial.printf("  Fan: %d\n", packet.fanStatus);
    Serial.printf("  Timestamp: %lu\n", packet.timestamp);
    Serial.printf("  Checksum: 0x%02X\n", packet.checksum);

    uint8_t calculatedChecksum = PacketValidator::calculateChecksum(packet);
    Serial.printf("  Calculated: 0x%02X\n", calculatedChecksum);

    if (!PacketValidator::validatePacket(packet))
    {
        // Invalid checksum - silently ignore
        Serial.println("❌ CHECKSUM MISMATCH - Packet rejected");
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
        return false;
    }
    Serial.println("✅ Checksum valid!");

    // Deduplicate based on timestamp
    static unsigned long lastPacketTimestamp = 0;
    Serial.printf("\n🔄 Checking for duplicates...\n");
    Serial.printf("  Current timestamp: %lu\n", packet.timestamp);
    Serial.printf("  Last timestamp: %lu\n", lastPacketTimestamp);

    if (packet.timestamp == lastPacketTimestamp)
    {
        // Duplicate packet - ignore
        Serial.println("⚠️  DUPLICATE - Ignoring");
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
        return false;
    }
    lastPacketTimestamp = packet.timestamp;
    Serial.println("✅ New packet (not duplicate)");

    // Accept STATUS packets from Weather Station
    Serial.printf("\n✔️  Checking acceptance criteria...\n");
    Serial.printf("  packetType == PKT_TYPE_STATUS? %d == %d? %s\n",
                  packet.packetType, PKT_TYPE_STATUS,
                  packet.packetType == PKT_TYPE_STATUS ? "YES" : "NO");
    Serial.printf("  nodeId == 1? %d == 1? %s\n",
                  packet.nodeId,
                  packet.nodeId == 1 ? "YES" : "NO");

    if (packet.packetType == PKT_TYPE_STATUS && packet.nodeId == 1)
    {
        packetCount++;

        Serial.println("\n✅✅✅ PACKET ACCEPTED! ✅✅✅");
        Serial.printf("📈 Total packets received: %lu\n", packetCount);

        printPacketHex(packet, "ACCEPTED");
        Serial.printf("  RSSI: %.1f dBm, SNR: %.1f dB\n", radio->getRSSI(), radio->getSNR());
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

        return true;
    }

    Serial.println("❌ REJECTED - Wrong packet type or node ID");
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

    // Ignore other packet types or wrong nodeId
    return false;
#else
    return false;
#endif
}
bool LoRaComm::sendPacket(const WeatherPacket &packet)
{
#ifdef ENABLE_LORA
    if (!loraReady || !radio)
        return false;

    // Currently unused - DoorNode only receives from WeatherStation
    // Reserved for future bidirectional communication
    int state = radio->transmit((uint8_t *)&packet, sizeof(WeatherPacket));

    // Restart receive mode after transmit
    radio->startReceive();

    return (state == RADIOLIB_ERR_NONE);
#else
    return false;
#endif
}
