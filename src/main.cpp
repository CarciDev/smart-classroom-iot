/**
 * Test Arduino Nano RTC/RGB Controller Communication
 *
 * This tests the serial connection between TTGO and Arduino Nano
 *
 * Wiring:
 * TTGO          Arduino Nano
 * GPIO 21 (RX)  → TX (Pin 1)
 * GPIO 22 (TX)  → RX (Pin 0)
 * GND           → GND
 *
 * Uses the old RTC pins (21/22) which are now free!
 *
 * Test sequence:
 * 1. Ping Nano
 * 2. Get current time
 * 3. Test RGB colors (Red, Green, Blue, Purple, Cyan, Yellow, White)
 * 4. Test buzzer with melody
 * 5. Repeat every 5 seconds
 */

#include <Arduino.h>
#include "NanoController.h"

// Serial1 for Nano communication on GPIO 21/22
HardwareSerial NanoSerial(1);
NanoController nano(&NanoSerial);

void setup()
{
    // USB Serial for debugging
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n╔═══════════════════════════════════════╗");
    Serial.println("║   Arduino Nano Communication Test    ║");
    Serial.println("║   TTGO LoRa32 Door Node              ║");
    Serial.println("╚═══════════════════════════════════════╝\n");

    Serial.println("Connecting to Arduino Nano...");
    Serial.println("Wiring:");
    Serial.println("  TTGO GPIO 21 (RX) → Nano TX (Pin 1)");
    Serial.println("  TTGO GPIO 22 (TX) → Nano RX (Pin 0)");
    Serial.println("  GND → GND");
    Serial.println();

    // Initialize Nano communication (UART1: RX=21, TX=22)
    if (nano.begin(9600, 21, 22))
    {
        Serial.println("✓ Arduino Nano connected!");
    }
    else
    {
        Serial.println("✗ Arduino Nano not responding!");
        Serial.println("  Check wiring and ensure Nano is running");
        Serial.println("  Nano should be powered separately (not from TTGO)");
    }

    Serial.println("\n═══════════════════════════════════════");
    Serial.println("Starting test sequence...");
    Serial.println("═══════════════════════════════════════\n");
}

void loop()
{
    static unsigned long lastTest = 0;

    if (millis() - lastTest > 5000)
    {
        lastTest = millis();

        // Test 1: Ping
        Serial.println("→ Testing PING...");
        if (nano.ping())
        {
            Serial.println("  ✓ PONG received");
        }
        else
        {
            Serial.println("  ✗ No response");
        }

        // Test 2: Get time
        Serial.println("\n→ Getting time from RTC...");
        char timeStr[32];
        if (nano.getTime(timeStr, sizeof(timeStr)))
        {
            Serial.print("  ✓ Time: ");
            Serial.println(timeStr);
        }
        else
        {
            Serial.println("  ✗ Failed to get time");
        }

        // Test 3: RGB colors
        Serial.println("\n→ Testing RGB LED colors...");

        Serial.println("  Red");
        nano.setRGB(255, 0, 0);
        delay(1000);

        Serial.println("  Green");
        nano.setRGB(0, 255, 0);
        delay(1000);

        Serial.println("  Blue");
        nano.setRGB(0, 0, 255);
        delay(1000);

        Serial.println("  Purple");
        nano.setRGB(128, 0, 128);
        delay(1000);

        Serial.println("  Cyan");
        nano.setRGB(0, 255, 255);
        delay(1000);

        Serial.println("  Yellow");
        nano.setRGB(255, 255, 0);
        delay(1000);

        Serial.println("  White");
        nano.setRGB(255, 255, 255);
        delay(1000);

        Serial.println("  Off");
        nano.setRGB(0, 0, 0);
        delay(500);

        // Test 4: Buzzer
        Serial.println("\n→ Testing Buzzer...");

        Serial.println("  Beep 1000Hz");
        nano.playBuzzer(1000, 300);
        delay(500);

        Serial.println("  Beep 2000Hz");
        nano.playBuzzer(2000, 300);
        delay(500);

        Serial.println("  Success melody");
        nano.playBuzzer(523, 200); // C
        delay(250);
        nano.playBuzzer(659, 200); // E
        delay(250);
        nano.playBuzzer(784, 400); // G
        delay(500);

        Serial.println("\n✓ Test cycle complete!");
        Serial.println("═══════════════════════════════════════\n");
    }
}