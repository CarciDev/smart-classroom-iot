/**
 * Test Arduino Nano RTC/RGB Controller Communication
 *
 * This tests the serial connection between TTGO and Arduino Nano
 *
 * Wiring:
 * TTGO          Arduino Nano
 * GPIO 16 (RX2) → TX (Pin 1)
 * GPIO 17 (TX2) → RX (Pin 0)
 * GND           → GND
 *
 * NOTE: You'll need to disconnect the Nano from your computer
 * before uploading to TTGO, or use different serial pins.
 *
 * Test sequence:
 * 1. Ping Nano
 * 2. Get current time
 * 3. Test RGB colors (Red, Green, Blue, Purple, Cyan, Yellow, White)
 * 4. Repeat
 */

#include <Arduino.h>
#include "NanoController.h"

// Serial2 for Nano communication
// RX2=GPIO16, TX2=GPIO17
HardwareSerial NanoSerial(2);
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
    Serial.println("  TTGO GPIO 16 (RX2) → Nano TX (Pin 1)");
    Serial.println("  TTGO GPIO 17 (TX2) → Nano RX (Pin 0)");
    Serial.println("  GND → GND");
    Serial.println();

    // Initialize Nano communication (UART2: RX=16, TX=17)
    if (nano.begin(9600))
    {
        Serial.println("✓ Arduino Nano connected!");
    }
    else
    {
        Serial.println("✗ Arduino Nano not responding!");
        Serial.println("  Check wiring and ensure Nano is running");
        Serial.println("  Make sure Nano is NOT connected to USB");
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
