/**
 * main_desk_node.cpp
 *
 * TTGO LoRa32 Desk Occupancy & Ergonomic Monitor
 * Main program entry point for desk-level occupancy tracking
 * and ergonomic posture feedback
 */

#include <Arduino.h>
#include "DeskNode.h"

// Create desk node instance
DeskNode deskNode;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║   TTGO LoRa32 Desk Node               ║");
    Serial.println("║   Occupancy & Ergonomic Monitor v1.0  ║");
    Serial.println("╚════════════════════════════════════════╝\n");

    // Initialize desk node
    if (!deskNode.begin())
    {
        Serial.println("❌ Desk Node initialization failed!");
        Serial.println("Check wiring and restart device");
        while (1)
        {
            delay(1000);
        }
    }

    Serial.println("✅ Desk Node ready!\n");
    Serial.println("📋 Operation:");
    Serial.println("   - Distance readings every 500ms (5-sample averaging)");
    Serial.println("   - LoRa transmission every 10 seconds @ 915 MHz");
    Serial.println("   - LED feedback: DISABLED (sensor only mode)\n");
    Serial.println("📏 Distance Categories:");
    Serial.println("   Empty: > 120cm");
    Serial.println("   Too Close: < 40cm");
    Serial.println("   Optimal: 40-70cm");
    Serial.println("   Too Far: > 70cm\n");
}

void loop()
{
    deskNode.update();
}
