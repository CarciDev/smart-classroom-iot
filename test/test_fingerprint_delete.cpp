/**
 * R503 Fingerprint Sensor - Delete Fingerprint Test for TTGO LoRa32
 *
 * Allows deletion of stored fingerprints by ID
 *
 * Pin Configuration for ESP32 (TTGO LoRa32):
 * - RX (Green wire from sensor TX): GPIO 23
 * - TX (White wire to sensor RX): GPIO 0 (BOOT pin)
 *
 * Expected Behavior:
 * 1. Lists all enrolled fingerprints
 * 2. Prompts for ID to delete (1-127)
 * 3. Deletes specified fingerprint
 * 4. Confirms deletion
 */

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>

// ESP32 Hardware Serial2
#define FINGERPRINT_RX 23
#define FINGERPRINT_TX 0

HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n\n=================================");
    Serial.println("   R503 Fingerprint Delete");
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
        while (1)
        {
            delay(1000);
        }
    }

    finger.getTemplateCount();

    Serial.println("Current fingerprint database:");
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

    if (finger.templateCount == 0)
    {
        Serial.println("⚠️  No fingerprints enrolled!");
        Serial.println("Nothing to delete.\n");
        while (1)
        {
            delay(1000);
        }
    }
    else
    {
        Serial.printf("Total enrolled: %d fingerprint(s)\n", finger.templateCount);
        Serial.printf("Capacity: %d\n", finger.capacity);
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    }

    // Turn LED red to indicate delete mode
    finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);
}

uint8_t readnumber(void)
{
    uint8_t num = 0;

    while (num == 0)
    {
        while (!Serial.available())
        {
            delay(10);
        }
        num = Serial.parseInt();
    }
    return num;
}

void loop()
{
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    Serial.println("Enter fingerprint ID to delete (1-127)");
    Serial.println("Or enter 999 to delete ALL fingerprints");
    Serial.print("ID: ");

    uint8_t id = readnumber();
    Serial.printf("%d\n\n", id);

    if (id == 999)
    {
        // Delete all fingerprints
        Serial.println("⚠️⚠️⚠️ WARNING ⚠️⚠️⚠️");
        Serial.println("This will DELETE ALL fingerprints!");
        Serial.println("Type 1 to confirm, or any other number to cancel:");
        Serial.print("Confirm: ");

        uint8_t confirm = readnumber();
        Serial.printf("%d\n\n", confirm);

        if (confirm == 1)
        {
            Serial.println("Deleting ALL fingerprints...");
            uint8_t p = finger.emptyDatabase();

            if (p == FINGERPRINT_OK)
            {
                Serial.println("✓✓✓ ALL FINGERPRINTS DELETED ✓✓✓");
                finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 20);
                delay(3000);
            }
            else
            {
                Serial.println("✗ Failed to delete database");
            }
        }
        else
        {
            Serial.println("Cancelled - no fingerprints deleted\n");
        }

        finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);
        return;
    }

    if (id == 0 || id > 127)
    {
        Serial.println("✗ Invalid ID! Must be 1-127\n");
        return;
    }

    Serial.printf("Deleting fingerprint ID #%d...\n", id);

    uint8_t p = finger.deleteModel(id);

    if (p == FINGERPRINT_OK)
    {
        Serial.println("✓✓✓ DELETED SUCCESSFULLY ✓✓✓");
        Serial.printf("Fingerprint ID #%d has been removed\n\n", id);

        // Flash red to confirm deletion
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);
    }
    else if (p == FINGERPRINT_PACKETRECIEVEERR)
    {
        Serial.println("✗ Communication error\n");
    }
    else if (p == FINGERPRINT_BADLOCATION)
    {
        Serial.println("✗ Could not delete from that location\n");
    }
    else if (p == FINGERPRINT_FLASHERR)
    {
        Serial.println("✗ Error accessing flash memory\n");
    }
    else
    {
        Serial.printf("✗ Unknown error: 0x%02X\n\n", p);
    }

    // Show updated count
    finger.getTemplateCount();
    Serial.printf("Remaining fingerprints: %d\n\n", finger.templateCount);
}
