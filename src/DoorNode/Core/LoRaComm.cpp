#include "LoRaComm.h"

// Interrupt flag for P2P mode
volatile bool packetReceived = false;
void IRAM_ATTR setFlag(void)
{
    packetReceived = true;
}

LoRaComm::LoRaComm()
    : radio(nullptr), loraModule(nullptr), node(nullptr),
      currentMode(MODE_WEATHER_P2P), loraReady(false),
      authPending(false), authResult(0), authRole(0)
{
    // Convert Byte Arrays to uint64_t for RadioLib
    uint8_t d[] = {TTN_DEV_EUI};
    uint8_t j[] = {TTN_JOIN_EUI};

    devEUI = 0;
    joinEUI = 0;

    for (int i = 0; i < 8; i++)
    {
        devEUI = (devEUI << 8) | d[i];
        joinEUI = (joinEUI << 8) | j[i];
    }
}

LoRaComm::~LoRaComm()
{
    if (node)
        delete node;
    if (radio)
        delete radio;
    if (loraModule)
        delete loraModule;
}

bool LoRaComm::begin()
{
    Serial.println("\n=== LoRa Initialization ===");

    // 1. Initialize Hardware
    loraModule = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);
    radio = new SX1276(loraModule);

    // 2. Initialize Radio
    Serial.print("  [Radio] Initializing SX1276... ");
    int state = radio->begin();
    if (state != RADIOLIB_ERR_NONE)
    {
        Serial.printf("Failed (code %d)\n", state);
        return false;
    }
    Serial.println("Success!");

    // 3. Setup LoRaWAN Node (US915 Sub-Band 2)
    // CRITICAL: '2' matches TTN FSB2 (Channels 8-15)
    node = new LoRaWANNode(radio, &US915, 2);
    // Disable dwell time limit entirely (US915 has no dwell restriction)
    node->setDwellTime(false, 0);

    // 4. Load Keys (Prepares session, does NOT transmit)
    Serial.print("  [LoRaWAN] Loading keys... ");
    node->beginOTAA(joinEUI, devEUI, nwkKey, appKey);
    Serial.println("Done.");

    // 5. Set Data Rate to DR3 (SF9/125kHz, ~115 byte payload)
    // This allows larger packets than DR0 (SF10/125kHz, 11 bytes max)
    Serial.print("  [LoRaWAN] Setting Data Rate to DR3... ");
    node->setDatarate(3);  // DR3 = SF9, allows up to 115 bytes
    Serial.println("Done.");

    // 6. Attempt Initial JOIN (Blocking)
    // With "Reset Join Nonces" enabled on TTN, this should succeed every boot
    Serial.println("  [LoRaWAN] ⏳ Sending Join Request (activateOTAA)...");
    state = node->activateOTAA();

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("  [LoRaWAN] ✅ JOIN SUCCESSFUL!");
        loraReady = true;
    }
    else
    {
        Serial.printf("  [LoRaWAN] ❌ Join Failed (code %d)\n", state);
        Serial.println("            (Will retry automatically on first login attempt)");
        loraReady = true; // Mark ready anyway so P2P can start
    }

    // 7. Switch to P2P Mode (Default State)
    setupP2P();

    return true;
}

void LoRaComm::setupP2P()
{
    // Reconfigure radio for Weather Station (P2P)
    radio->begin(915.0, 125.0, 9, 7, 0x12, 17);
    radio->setDio0Action(setFlag, RISING);
    radio->startReceive();

    currentMode = MODE_WEATHER_P2P;
    Serial.println("  [LoRa] Mode: P2P (Listening for Weather)");
}

void LoRaComm::requestAuth(String username, String password)
{
    pendingUser = username;
    pendingPass = password;
    authPending = true;
    authResult = 0; // Pending
    authRole = 0;   // Reset role
}

void LoRaComm::update()
{
    // Handle outgoing Auth Requests
    if (authPending)
    {
        // 1. Pause P2P
        currentMode = MODE_LORAWAN;
        Serial.println("\n  [LoRa] Mode: LoRaWAN (Authentication)");

        // 2. Check Connection
        // If not activated, try joining again
        if (!node->isActivated())
        {
            Serial.println("  [LoRaWAN] Not joined. Attempting to join now...");

            // Reload keys just in case
            node->beginOTAA(joinEUI, devEUI, nwkKey, appKey);
            node->setDatarate(3);  // Set DR3 for larger payload support
            int joinState = node->activateOTAA();

            if (joinState != RADIOLIB_ERR_NONE)
            {
                Serial.printf("  [LoRaWAN] Join Failed: %d. Aborting.\n", joinState);
                authResult = 2; // Failed
                authPending = false;
                setupP2P();
                return;
            }
            Serial.println("  [LoRaWAN] Joined!");
        }

        // Ensure data rate is set (in case it was reset)
        node->setDatarate(3);

        // 3. Send Packet
        Serial.printf("  [LoRaWAN] Sending Auth for user: %s\n", pendingUser.c_str());

        // Payload format must match cloud function: "a:userId:password"
        String payload = "a:" + pendingUser + ":" + pendingPass;
        size_t payloadLen = payload.length();
        uint8_t buffer[payloadLen];
        // Copy string bytes directly without null terminator
        memcpy(buffer, payload.c_str(), payloadLen);
        Serial.printf("  [LoRaWAN] Payload: \"%s\" (%d bytes)\n", payload.c_str(), payloadLen);

        // Variables for Downlink
        uint8_t downlink[10];
        size_t downSize = 0;

        // Send & Wait for Downlink
        int state = node->sendReceive(buffer, payloadLen, 1, downlink, &downSize);

        if (state == RADIOLIB_ERR_NONE)
        {
            Serial.println("  [LoRaWAN] ✅ Packet Sent & Ack Received!");

            // Check for Downlink Response
            if (downSize > 0)
            {
                Serial.printf("  [LoRaWAN] 📥 Downlink received: %d bytes\n", downSize);
                Serial.print("  [LoRaWAN] Raw bytes: ");
                for (size_t i = 0; i < downSize; i++) {
                    Serial.printf("%02X ", downlink[i]);
                }
                Serial.println();

                uint8_t success = downlink[0];
                uint8_t role = (downSize > 1) ? downlink[1] : 0;
                Serial.printf("  [LoRaWAN] Decoded: success=%u, role=%u\n", success, role);
                authResult = (success == 1) ? 1 : 2;
                authRole = role;  // Store role for web server
            }
            else
            {
                Serial.println("  [LoRaWAN] ⚠️  No downlink in RX windows!");
                Serial.println("  [LoRaWAN] Sending 2nd uplink to retrieve queued downlink...");

                // The webhook queued the downlink, but it missed our RX windows
                // Send a short "poll" packet to open new RX windows and receive it
                delay(500); // Brief delay before retry

                uint8_t pollMsg[] = {'p'}; // Single byte poll
                state = node->sendReceive(pollMsg, 1, 1, downlink, &downSize);

                if (state == RADIOLIB_ERR_NONE && downSize > 0)
                {
                    Serial.printf("  [LoRaWAN] 📥 Downlink received on 2nd attempt: %d bytes\n", downSize);
                    Serial.print("  [LoRaWAN] Raw bytes: ");
                    for (size_t i = 0; i < downSize; i++) {
                        Serial.printf("%02X ", downlink[i]);
                    }
                    Serial.println();

                    uint8_t success = downlink[0];
                    uint8_t role = (downSize > 1) ? downlink[1] : 0;
                    Serial.printf("  [LoRaWAN] Decoded: success=%u, role=%u\n", success, role);
                    authResult = (success == 1) ? 1 : 2;
                    authRole = role;
                }
                else
                {
                    Serial.println("  [LoRaWAN] ❌ Still no downlink after retry");
                    authResult = 2;
                    authRole = 0;
                }
            }
        }
        else if (state == RADIOLIB_ERR_RX_TIMEOUT)
        {
            Serial.println("  [LoRaWAN] ❌ No Downlink (timeout) -> Fail");
            authResult = 2;
        }
        else
        {
            Serial.printf("  [LoRaWAN] ❌ Transmission Failed: %d", state);
            // Decode common error codes
            if (state == -4) {
                Serial.println(" (PACKET_TOO_LONG)");
                Serial.printf("            Payload size: %d bytes\n", payloadLen);
                Serial.println("            ⚠️  Max payload at DR0 is 11 bytes!");
                Serial.println("            Try: 1) Shorter username 2) Higher data rate");
            } else if (state == -1114) {
                Serial.println(" (DWELL_TIME_EXCEEDED - packet too large)");
            } else if (state == -16) {
                Serial.println(" (CHIP_NOT_FOUND)");
            } else if (state == -706) {
                Serial.println(" (JOIN_FAILED)");
            } else {
                Serial.println();
            }
            authResult = 2;
        }

        authPending = false;

        // 4. Return to P2P
        setupP2P();
    }
}

bool LoRaComm::checkMessages(WeatherPacket &packet)
{
    if (currentMode != MODE_WEATHER_P2P || !packetReceived)
        return false;

    packetReceived = false;

    int state = radio->readData((uint8_t *)&packet, sizeof(WeatherPacket));

    if (state == RADIOLIB_ERR_NONE)
    {
        if (packet.nodeId == 1 && packet.packetType == 0 &&
            packetChecksumValid(packet))
        {
            radio->startReceive();
            return true;
        }
    }

    radio->startReceive();
    return false;
}

bool LoRaComm::checkNotifications(NotificationPacket &packet)
{
    if (currentMode != MODE_WEATHER_P2P || !packetReceived)
        return false;

    // Check packet length first to determine type without consuming the buffer
    // WeatherPacket = 20 bytes, NotificationPacket = 87 bytes
    size_t packetLength = radio->getPacketLength();

    // If it's not the right size for a notification, leave it for checkMessages
    if (packetLength != sizeof(NotificationPacket))
    {
        return false;  // Don't consume flag, let checkMessages handle it
    }

    // It's a notification packet - consume the flag and read the data
    packetReceived = false;
    int state = radio->readData((uint8_t *)&packet, sizeof(NotificationPacket));

    if (state == RADIOLIB_ERR_NONE)
    {
        // Verify it's actually a notification packet type
        if (packet.packetType == PKT_TYPE_ALERT)
        {
            radio->startReceive();
            return true;
        }
    }

    // Failed to read or wrong packet type - restart receive
    radio->startReceive();
    return false;
}

bool LoRaComm::checkOccupancy(OccupancyPacket &packet)
{
    if (currentMode != MODE_WEATHER_P2P || !packetReceived)
        return false;

    // Check packet length first to determine type without consuming the buffer
    // OccupancyPacket = 13 bytes
    size_t packetLength = radio->getPacketLength();

    // If it's not the right size for an occupancy packet, leave it for other handlers
    if (packetLength != sizeof(OccupancyPacket))
    {
        return false;  // Don't consume flag, let other handlers check it
    }

    // It's an occupancy packet - consume the flag and read the data
    packetReceived = false;
    int state = radio->readData((uint8_t *)&packet, sizeof(OccupancyPacket));

    if (state == RADIOLIB_ERR_NONE)
    {
        // Verify it's actually an occupancy packet type
        if (packet.packetType == PKT_TYPE_OCCUPANCY && packetChecksumValid(packet))
        {
            radio->startReceive();
            return true;
        }
    }

    // Failed to read or wrong packet type - restart receive
    radio->startReceive();
    return false;
}

int LoRaComm::getAuthStatus()
{
    int res = authResult;
    if (res != 0)
        authResult = 0;
    return res;
}

int LoRaComm::getAuthRole()
{
    return authRole;
}
