#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

// ==========================================
// LoRa PING-PONG TEST
// ==========================================
// Uncomment the following line to make this device the SENDER (Master)
// Comment it out to make this device the RECEIVER (Slave)
// #define IS_SENDER
// ==========================================

// LoRa Pin Definitions (TTGO LoRa32 v1)
#define LORA_CS 18
#define LORA_DIO0 26
#define LORA_RST 23
#define LORA_DIO1 33

// LoRa Configuration
#define LORA_FREQUENCY 915.0
#define LORA_BANDWIDTH 125.0
#define LORA_SPREADING_FACTOR 9
#define LORA_CODING_RATE 7
#define LORA_SYNC_WORD 0x12
#define LORA_TX_POWER 17

SX1276 *radio = nullptr;
Module *loraModule = nullptr;

void setup()
{
    Serial.begin(115200);
    while (!Serial)
        ;
    delay(1000);

    Serial.println("\n=== LoRa Connectivity Test ===");
#ifdef IS_SENDER
    Serial.println("Mode: SENDER (Master)");
#else
    Serial.println("Mode: RECEIVER (Slave)");
#endif

    // Initialize LoRa
    loraModule = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);
    radio = new SX1276(loraModule);

    Serial.print("[LoRa] Initializing ... ");
    int state = radio->begin(LORA_FREQUENCY, LORA_BANDWIDTH, LORA_SPREADING_FACTOR, LORA_CODING_RATE, LORA_SYNC_WORD, LORA_TX_POWER);

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("success!");
    }
    else
    {
        Serial.print("failed, code ");
        Serial.println(state);
        while (true)
            ;
    }
}

void loop()
{
#ifdef IS_SENDER
    // SENDER MODE
    Serial.print("[LoRa] Sending packet ... ");
    String msg = "PING " + String(millis());
    int state = radio->transmit(msg);

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("success!");
    }
    else
    {
        Serial.print("failed, code ");
        Serial.println(state);
    }

    delay(2000);

#else
    // RECEIVER MODE
    String str;
    int state = radio->receive(str);

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.print("[LoRa] Received packet: ");
        Serial.print(str);
        Serial.print(" (RSSI: ");
        Serial.print(radio->getRSSI());
        Serial.print(" dBm, SNR: ");
        Serial.print(radio->getSNR());
        Serial.println(" dB)");
    }
    else if (state == RADIOLIB_ERR_RX_TIMEOUT)
    {
        // Timeout is expected if we are polling
    }
    else
    {
        Serial.print("[LoRa] Receive failed, code ");
        Serial.println(state);
    }
#endif
}
