/**
 * TTGO LoRa32 - GOLDEN MASTER TEST
 * * FIX: Added Sub-Band 2 (Required for TTN US915)
 */

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

// ================= CONFIGURATION =================
uint64_t joinEUI = 0x0000000000000000;
uint64_t devEUI = 0x70B3D57ED0074284;
// Use your LATEST generated key (49C3...)
uint8_t appKey[] = {0x49, 0xC3, 0xE3, 0x46, 0x3E, 0x54, 0x9E, 0xA5, 0xB6, 0xCC, 0x2E, 0x8C, 0x3E, 0xE8, 0x84, 0x74};
uint8_t nwkKey[] = {0x49, 0xC3, 0xE3, 0x46, 0x3E, 0x54, 0x9E, 0xA5, 0xB6, 0xCC, 0x2E, 0x8C, 0x3E, 0xE8, 0x84, 0x74};

// Pins for TTGO v1.6.1
#define LORA_CS 18
#define LORA_DIO0 26
#define LORA_RST 23
#define LORA_DIO1 33

SX1276 radio = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);

// CRITICAL FIX: The '2' selects Channels 8-15 (TTN Standard)
LoRaWANNode node(&radio, &US915, 2);

void setup()
{
    Serial.begin(115200);
    delay(3000);

    Serial.println("\n╔══════════════════════════════════╗");
    Serial.println("║      TTN CONNECTION TEST         ║");
    Serial.println("╚══════════════════════════════════╝");

    // 1. Init Radio
    Serial.print("[Radio] Initializing... ");
    int state = radio.begin();
    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("Success!");
    }
    else
    {
        Serial.printf("Failed! Code: %d\n", state);
        while (true)
            ;
    }

    // 2. Setup Keys
    Serial.print("[LoRaWAN] Loading keys... ");
    node.beginOTAA(joinEUI, devEUI, nwkKey, appKey);
    Serial.println("Done.");

    // 3. Force Join Now
    Serial.println("[LoRaWAN] ⏳ Sending Join Request (activateOTAA)...");

    // This blocks until success or timeout
    state = node.activateOTAA();

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("\n🎉 [LoRaWAN] JOIN SUCCESSFUL!");
    }
    else
    {
        Serial.printf("\n❌ [LoRaWAN] Join FAILED. Error Code: %d\n", state);
    }
}

void loop()
{
    static unsigned long lastTx = 0;
    if (millis() - lastTx > 15000)
    {
        lastTx = millis();

        // If not joined, retry
        if (!node.isActivated())
        { // Changed from isJoined to isActivated for newer lib
            Serial.println("[LoRaWAN] Not joined. Retrying...");
            node.activateOTAA();
            return;
        }

        Serial.print("\n[LoRaWAN] Sending Uplink... ");
        uint8_t payload[] = {'H', 'i'};
        int state = node.sendReceive(payload, sizeof(payload));

        if (state == RADIOLIB_ERR_NONE)
            Serial.println("✅ Sent!");
        else
            Serial.printf("❌ Error: %d\n", state);
    }
}