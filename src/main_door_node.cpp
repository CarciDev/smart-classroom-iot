#include <Arduino.h>
#include "DoorNode.h"

DoorNode doorNode;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║   TTGO LoRa32 Door Node System         ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    if (!doorNode.begin())
    {
        Serial.println("❌ Door Node initialization failed!");
    }

    Serial.println("✅ Door Node ready!");
}

void loop()
{
    doorNode.update();
}