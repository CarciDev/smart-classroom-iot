/**
 * test_relay.cpp
 *
 * Individual test for SRD-05VDC-SL-C Relay and DC Motor
 * Pin: GPIO 0 (BOOT button pin)
 * WARNING: Don't hold BOOT button during power-on!
 */

#include <Arduino.h>

#define RELAY_PIN 0
#define RELAY_ACTIVE_HIGH true

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════════════╗");
    Serial.println("║    SRD-05VDC-SL-C Relay & Motor Test   ║");
    Serial.println("╚════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Control Pin: GPIO 0");
    Serial.println("Wiring:");
    Serial.println("  Control Side:");
    Serial.println("    Relay VCC → 5V");
    Serial.println("    Relay GND → GND");
    Serial.println("    Relay IN → GPIO 0");
    Serial.println();
    Serial.println("  Load Side (Screw Terminals):");
    Serial.println("    Motor RED wire → COM terminal");
    Serial.println("    External Power + → NO terminal");
    Serial.println("    Motor BLACK wire → External Power -");
    Serial.println();

    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, RELAY_ACTIVE_HIGH ? LOW : HIGH); // Start OFF

    Serial.println("Relay initialized (OFF).");
    Serial.println("⚠️  ENSURE MOTOR IS CONNECTED!");
    Serial.println();
    Serial.println("Starting relay test cycle in 2 seconds...\n");
    delay(2000);
}

void loop()
{
    Serial.println("═══════════════════════════════════════");
    Serial.println("  Test Cycle: ON (3s) → OFF (2s)");
    Serial.println("═══════════════════════════════════════");

    // Turn relay ON
    Serial.println("\n→ Relay ON");
    Serial.println("  🔊 Listen for CLICK");
    Serial.println("  ⚙️  Motor should SPIN");
    digitalWrite(RELAY_PIN, RELAY_ACTIVE_HIGH ? HIGH : LOW);

    for (int i = 3; i > 0; i--)
    {
        Serial.print("  ");
        Serial.print(i);
        Serial.println(" seconds remaining...");
        delay(1000);
    }

    // Turn relay OFF
    Serial.println("\n→ Relay OFF");
    Serial.println("  Motor should STOP");
    digitalWrite(RELAY_PIN, RELAY_ACTIVE_HIGH ? LOW : HIGH);

    for (int i = 2; i > 0; i--)
    {
        Serial.print("  ");
        Serial.print(i);
        Serial.println(" seconds remaining...");
        delay(1000);
    }

    Serial.println("\n✓ Cycle complete!");
    Serial.println();

    // Check status
    Serial.println("Status Check:");
    Serial.println("  [ ] Did you hear relay click?");
    Serial.println("  [ ] Did motor spin when ON?");
    Serial.println("  [ ] Did motor stop when OFF?");
    Serial.println();
    Serial.println("If all YES → Relay working correctly!");
    Serial.println("If NO → Check troubleshooting in WIRING_GUIDE.md");
    Serial.println();
    Serial.println("Repeating cycle in 3 seconds...\n");
    delay(3000);
}
