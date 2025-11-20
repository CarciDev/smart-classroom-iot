/**
 * R503 Fingerprint Sensor - LED Ring Test for TTGO LoRa32
 *
 * Tests the bi-color LED ring on the R503 sensor
 *
 * Pin Configuration for ESP32 (TTGO LoRa32):
 * - RX (Green wire from sensor TX): GPIO 23
 * - TX (White wire to sensor RX): GPIO 0 (BOOT pin)
 *
 * Expected Behavior:
 * Cycles through LED patterns:
 * 1. Solid Red (250ms)
 * 2. Solid Blue (250ms)
 * 3. Solid Purple (250ms)
 * 4. Flashing Red (2s)
 * 5. Breathing Blue (3s)
 * 6. Gradual On Purple (2s)
 * 7. Gradual Off Purple (2s)
 * 8. Repeat
 */

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>

// ESP32 Hardware Serial2
#define FINGERPRINT_RX 39
#define FINGERPRINT_TX 0

HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n\n=================================");
    Serial.println("   R503 LED Ring Test");
    Serial.println("   TTGO LoRa32 - Door Node");
    Serial.println("=================================\n");

    // Initialize UART2
    mySerial.begin(57600, SERIAL_8N1, FINGERPRINT_RX, FINGERPRINT_TX);
    delay(100);

    Serial.println("Initializing fingerprint sensor...");

    if (finger.verifyPassword())
    {
        Serial.println("✓ Found R503 fingerprint sensor!\n");
    }
    else
    {
        Serial.println("✗ Did not find fingerprint sensor :(");
        Serial.println("\nCheck wiring:");
        Serial.printf("  RX: GPIO %d → Sensor TX (green)\n", FINGERPRINT_RX);
        Serial.printf("  TX: GPIO %d → Sensor RX (white)\n", FINGERPRINT_TX);
        Serial.println("  VCC → 3.3V or 5V");
        Serial.println("  GND → GND\n");
        while (1)
        {
            delay(1000);
        }
    }

    Serial.println("Reading sensor parameters...");
    finger.getParameters();
    Serial.printf("Status: 0x%02X\n", finger.status_reg);
    Serial.printf("System ID: 0x%04X\n", finger.system_id);
    Serial.printf("Capacity: %d\n", finger.capacity);
    Serial.printf("Security level: %d\n", finger.security_level);
    Serial.printf("Device address: 0x%08X\n", finger.device_addr);
    Serial.printf("Packet length: %d\n", finger.packet_len);
    Serial.printf("Baud rate: %d\n\n", finger.baud_rate);

    Serial.println("=================================");
    Serial.println("Starting LED ring test cycle...");
    Serial.println("=================================\n");
}

void loop()
{
    // Test 1: Solid Red
    Serial.println("LED: Solid RED");
    finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);
    delay(250);

    // Test 2: Solid Blue
    Serial.println("LED: Solid BLUE");
    finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_BLUE);
    delay(250);

    // Test 3: Solid Purple (Red + Blue)
    Serial.println("LED: Solid PURPLE");
    finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
    delay(250);

    Serial.println();

    // Test 4: Flashing Red (error indication)
    Serial.println("LED: Flashing RED (error pattern)");
    Serial.println("     Speed: 25, Count: 10 flashes");
    finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
    delay(2000);

    // Test 5: Breathing Blue (waiting pattern)
    Serial.println("LED: Breathing BLUE (waiting pattern)");
    Serial.println("     Speed: 100");
    finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    delay(3000);

    // Test 6: Gradual On Purple (success pattern)
    Serial.println("LED: Gradual ON PURPLE (success pattern)");
    Serial.println("     Speed: 200");
    finger.LEDcontrol(FINGERPRINT_LED_GRADUAL_ON, 200, FINGERPRINT_LED_PURPLE);
    delay(2000);

    // Test 7: Gradual Off Purple
    Serial.println("LED: Gradual OFF PURPLE");
    Serial.println("     Speed: 200");
    finger.LEDcontrol(FINGERPRINT_LED_GRADUAL_OFF, 200, FINGERPRINT_LED_PURPLE);
    delay(2000);

    // Test 8: Turn off
    Serial.println("LED: OFF\n");
    finger.LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_BLUE);
    delay(1000);

    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    Serial.println("LED test cycle complete!");
    Serial.println("Repeating...\n");
    delay(1000);
}
