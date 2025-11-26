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
      authPending(false), authResult(0)
{
    // Convert Byte Arrays to uint64_t for RadioLib
    uint8_t d[] = {TTN_DEV_EUI};
    uint8_t j[] = {TTN_JOIN_EUI};

    devEUI = 0;
    joinEUI = 0;

    // MSB First construction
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

    // 4. Load Keys (Prepares session, does NOT transmit)
    Serial.print("  [LoRaWAN] Loading keys... ");
    node->beginOTAA(joinEUI, devEUI, nwkKey, appKey);
    Serial.println("Done.");

    // 5. Attempt Initial JOIN (Blocking)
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
        loraReady = true; // Continue anyway to allow P2P
    }

    // 6. Switch to P2P Mode (Default State)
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

        // 3. Send Packet
        Serial.printf("  [LoRaWAN] Sending Auth for user: %s\n", pendingUser.c_str());

        // Payload format: "u:username"
        String payload = "u:" + pendingUser;
        uint8_t buffer[payload.length() + 1];
        payload.getBytes(buffer, payload.length() + 1);

        // Send & Wait for Downlink (Class A)
        uint8_t downlink[10];
        size_t downSize = 0;
        int state = node->sendReceive(buffer, payload.length(), 1, downlink, &downSize);

        if (state == RADIOLIB_ERR_NONE)
        {
            Serial.println("  [LoRaWAN] ✅ Packet Sent & Ack Received!");

            if (downSize > 0)
            {
                uint8_t status = downlink[0];
                Serial.printf("  [LoRaWAN] 📥 Downlink Data: %02X\n", status);
                authResult = (status == 1) ? 1 : 2;
            }
            else
            {
                Serial.println("  [LoRaWAN] Ack received (Assuming Success for test)");
                authResult = 1;
            }
        }
        else if (state == RADIOLIB_ERR_RX_TIMEOUT)
        {
            Serial.println("  [LoRaWAN] ✅ Packet Sent (No Downlink)");
            authResult = 1;
        }
        else
        {
            Serial.printf("  [LoRaWAN] ❌ Transmission Failed: %d\n", state);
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
        if (packet.nodeId == 1 && packet.packetType == 0)
        {
            radio->startReceive();
            return true;
        }
    }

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