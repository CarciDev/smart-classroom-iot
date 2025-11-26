/**
 * TTGO LoRa32 - GOLDEN MASTER TEST (Overwrite src/main_ttn_test.cpp)
 * * FIXES APPLIED:
 * 1. Updated AppKey to your new generated key (49C3...)
 * 2. Added Sub-Band 2 (Required for US915 TTN)
 * 3. Corrected Join Logic (activateOTAA vs beginOTAA)
 */

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

// ================= CONFIGURATION =================
// 1. PINS (Verified for TTGO v1.6.1)
#define LORA_CS 18
#define LORA_DIO0 26
#define LORA_DIO1 33
#ifdef LORA_RST
#undef LORA_RST
#endif
#define LORA_RST 23 // CRITICAL FIX

// 2. KEYS (Updated to your new 49C3... key)
uint64_t joinEUI = 0x0000000000000000;
uint64_t devEUI = 0x70B3D57ED0074284;
uint8_t appKey[] = {0x49, 0xC3, 0xE3, 0x46, 0x3E, 0x54, 0x9E, 0xA5, 0xB6, 0xCC, 0x2E, 0x8C, 0x3E, 0xE8, 0x84, 0x74};
uint8_t nwkKey[] = {0x49, 0xC3, 0xE3, 0x46, 0x3E, 0x54, 0x9E, 0xA5, 0xB6, 0xCC, 0x2E, 0x8C, 0x3E, 0xE8, 0x84, 0x74};

// 3. RADIO SETUP
SX1276 radio = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);

// CRITICAL: '2' = Sub-Band 2 (Channels 8-15)
LoRaWANNode node(&radio, &US915, 2);

void setup()
{
    Serial.begin(115200);
    delay(3000);

    Serial.println("\n╔══════════════════════════════════╗");
    Serial.println("║    TTN GOLDEN MASTER TEST        ║");
    Serial.println("╚══════════════════════════════════╝");

    // Init Radio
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

    // Prepare Keys
    Serial.print("[LoRaWAN] Loading keys... ");
    node.beginOTAA(joinEUI, devEUI, nwkKey, appKey);
    Serial.println("Done.");

    // Execution Join
    Serial.println("[LoRaWAN] ⏳ Sending Join Request (Please wait)...");
    state = node.activateOTAA();

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("\n🎉 [LoRaWAN] JOIN SUCCESSFUL!");
        Serial.println("   Your hardware, keys, and network are perfect.");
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

        // Verify connection before sending
        if (!node.isActivated())
        {
            Serial.println("[LoRaWAN] Not connected. Retrying Join...");
            node.activateOTAA();
            return;
        }

        Serial.print("\n[LoRaWAN] Sending Uplink... ");
        uint8_t payload[] = {'H', 'i'};
        int state = node.sendReceive(payload, sizeof(payload));

        if (state == RADIOLIB_ERR_NONE)
        {
            Serial.println("✅ Sent! (Ack Received)");
        }
        else if (state == RADIOLIB_ERR_RX_TIMEOUT)
        {
            Serial.println("✅ Sent! (No Downlink)");
        }
        else
        {
            Serial.printf("❌ Error: %d\n", state);
        }
    }
}