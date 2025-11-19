/**
 * main_door_node.cpp
 *
 * TTGO LoRa32 Door Node
 * Main program entry point for room status display
 */

#include <Arduino.h>
#include "DoorNode.h"

// Create door node instance
DoorNode doorNode;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║   TTGO LoRa32 Door Node System         ║");
    Serial.println("║   Room Status Display v1.0             ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    // Initialize door node
    if (!doorNode.begin())
    {
        Serial.println("❌ Door Node initialization failed!");
        while (1)
        {
            delay(1000);
        }
    }

    Serial.println("✅ Door Node ready!\n");
    Serial.println("📋 Controls:");
    Serial.println("   - Fingerprint Authentication: Place finger on R503 sensor");
    Serial.println("   - Successful match: PASSWORD mode (shows PIN for 30 seconds)");
    Serial.println("   - Failed match: LED/audio feedback only, remains in STATUS mode");
    Serial.println("   - STATUS mode: Shows room occupancy, comfort, and web QR code");
    Serial.println("   - Web Interface: Scan QR or visit IP to toggle password display\n");
}

void loop()
{
    doorNode.update();
}
