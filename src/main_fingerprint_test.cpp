/**
 * R503 Fingerprint Sensor - Enrollment Test for TTGO LoRa32
 *
 * Adapted from Adafruit Fingerprint Sensor Library examples
 *
 * Pin Configuration for ESP32 (TTGO LoRa32):
 * - RX (Green wire from sensor TX): GPIO 23
 * - TX (White wire to sensor RX): GPIO 0 (BOOT pin - don't hold during power-on!)
 *
 * IMPORTANT: GPIO 0 is the BOOT pin. Do not hold the BOOT button during power-on
 * or the ESP32 will enter bootloader mode instead of running the program.
 *
 * Expected Behavior:
 * 1. Sensor initializes at 57600 baud
 * 2. Prompts for fingerprint ID (1-127)
 * 3. Scans finger twice
 * 4. Creates and stores template
 * 5. LED ring provides visual feedback
 */

#include <Arduino.h>
#include <Adafruit_Fingerprint.h>

// ESP32 Hardware Serial2
// RX2 = GPIO 23 (sensor TX - green wire)
// TX2 = GPIO 0 (sensor RX - white wire) ⚠️ BOOT pin
#define FINGERPRINT_RX 39
#define FINGERPRINT_TX 0

// Create hardware serial for fingerprint sensor
HardwareSerial mySerial(2); // Use UART2

Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

uint8_t id;

// Forward declaration
uint8_t getFingerprintEnroll();

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n\n=================================");
    Serial.println("   R503 Fingerprint Enrollment");
    Serial.println("   TTGO LoRa32 - Door Node");
    Serial.println("=================================\n");

    // Initialize UART2 for fingerprint sensor
    mySerial.begin(57600, SERIAL_8N1, FINGERPRINT_RX, FINGERPRINT_TX);
    delay(100);

    Serial.println("Initializing fingerprint sensor...");
    Serial.printf("RX: GPIO %d (sensor TX - green wire)\n", FINGERPRINT_RX);
    Serial.printf("TX: GPIO %d (sensor RX - white wire)\n", FINGERPRINT_TX);
    Serial.println("⚠️  GPIO 0 is BOOT pin - don't hold button during startup!\n");

    // Verify sensor connection
    if (finger.verifyPassword())
    {
        Serial.println("✓ Found R503 fingerprint sensor!");
    }
    else
    {
        Serial.println("✗ Did not find fingerprint sensor :(");
        Serial.println("\nTroubleshooting:");
        Serial.println("- Check wiring (RX/TX, VCC, GND)");
        Serial.println("- Verify sensor power (3.3V or 5V)");
        Serial.println("- Make sure baud rate is 57600");
        Serial.println("- GPIO 0 might be held LOW (release BOOT button)");
        while (1)
        {
            delay(1000);
        }
    }

    Serial.println("\nReading sensor parameters...");
    finger.getParameters();
    Serial.printf("Status: 0x%02X\n", finger.status_reg);
    Serial.printf("System ID: 0x%04X\n", finger.system_id);
    Serial.printf("Capacity: %d fingerprints\n", finger.capacity);
    Serial.printf("Security level: %d\n", finger.security_level);
    Serial.printf("Device address: 0x%08X\n", finger.device_addr);
    Serial.printf("Packet length: %d bytes\n", finger.packet_len);
    Serial.printf("Baud rate: %d\n", finger.baud_rate);

    Serial.println("\n=================================");
    Serial.println("Ready to enroll fingerprints!");
    Serial.println("=================================\n");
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
    Serial.println("Please type the ID # (1-127) to save this finger:");
    Serial.print("Enter ID: ");

    id = readnumber();

    if (id == 0 || id > 127)
    {
        Serial.println("\n✗ Invalid ID! Must be between 1-127");
        return;
    }

    Serial.printf("%d\n\n", id);
    Serial.printf("Enrolling fingerprint as ID #%d\n", id);
    Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

    // Turn LED blue for enrollment mode
    finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_BLUE);

    while (!getFingerprintEnroll())
        ;
}

uint8_t getFingerprintEnroll()
{
    int p = -1;

    Serial.printf(">>> Waiting for finger on sensor (ID #%d)...\n", id);

    // Turn LED breathing blue to indicate ready
    finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

    while (p != FINGERPRINT_OK)
    {
        p = finger.getImage();
        switch (p)
        {
        case FINGERPRINT_OK:
            Serial.println("✓ Image captured!");
            finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_BLUE);
            break;
        case FINGERPRINT_NOFINGER:
            Serial.print(".");
            break;
        case FINGERPRINT_PACKETRECIEVEERR:
            Serial.println("✗ Communication error");
            break;
        case FINGERPRINT_IMAGEFAIL:
            Serial.println("✗ Imaging error");
            break;
        default:
            Serial.println("✗ Unknown error");
            break;
        }
    }

    // Convert image to template
    p = finger.image2Tz(1);
    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("✓ Image converted to template");
        break;
    case FINGERPRINT_IMAGEMESS:
        Serial.println("✗ Image too messy - try again");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        return p;
    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        return p;
    case FINGERPRINT_FEATUREFAIL:
    case FINGERPRINT_INVALIDIMAGE:
        Serial.println("✗ Could not find fingerprint features");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        return p;
    default:
        Serial.println("✗ Unknown error");
        return p;
    }

    Serial.println("\n>>> Remove finger...");
    finger.LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_RED);
    delay(2000);

    p = 0;
    while (p != FINGERPRINT_NOFINGER)
    {
        p = finger.getImage();
    }

    Serial.printf("\n>>> Place SAME finger again (ID #%d)...\n", id);
    finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_PURPLE);

    p = -1;
    while (p != FINGERPRINT_OK)
    {
        p = finger.getImage();
        switch (p)
        {
        case FINGERPRINT_OK:
            Serial.println("✓ Image captured!");
            finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
            break;
        case FINGERPRINT_NOFINGER:
            Serial.print(".");
            break;
        case FINGERPRINT_PACKETRECIEVEERR:
            Serial.println("✗ Communication error");
            break;
        case FINGERPRINT_IMAGEFAIL:
            Serial.println("✗ Imaging error");
            break;
        default:
            Serial.println("✗ Unknown error");
            break;
        }
    }

    // Convert second image
    p = finger.image2Tz(2);
    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("✓ Image converted to template");
        break;
    case FINGERPRINT_IMAGEMESS:
        Serial.println("✗ Image too messy - try again");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        return p;
    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        return p;
    case FINGERPRINT_FEATUREFAIL:
    case FINGERPRINT_INVALIDIMAGE:
        Serial.println("✗ Could not find fingerprint features");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        return p;
    default:
        Serial.println("✗ Unknown error");
        return p;
    }

    // Create model from both templates
    Serial.print("\n>>> Creating fingerprint model for ID #");
    Serial.println(id);

    p = finger.createModel();
    if (p == FINGERPRINT_OK)
    {
        Serial.println("✓ Fingerprints matched!");
    }
    else if (p == FINGERPRINT_PACKETRECIEVEERR)
    {
        Serial.println("✗ Communication error");
        return p;
    }
    else if (p == FINGERPRINT_ENROLLMISMATCH)
    {
        Serial.println("✗ Fingerprints did not match - try again");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        return p;
    }
    else
    {
        Serial.println("✗ Unknown error");
        return p;
    }

    // Store model
    Serial.printf(">>> Storing model in slot #%d...\n", id);
    p = finger.storeModel(id);
    if (p == FINGERPRINT_OK)
    {
        Serial.println("\n✓✓✓ ENROLLMENT SUCCESSFUL! ✓✓✓");
        Serial.printf("Fingerprint stored as ID #%d\n\n", id);

        // Success feedback - gradual green
        finger.LEDcontrol(FINGERPRINT_LED_GRADUAL_ON, 200, FINGERPRINT_LED_PURPLE);
        delay(1000);
        finger.LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_BLUE);
    }
    else if (p == FINGERPRINT_PACKETRECIEVEERR)
    {
        Serial.println("✗ Communication error");
        return p;
    }
    else if (p == FINGERPRINT_BADLOCATION)
    {
        Serial.println("✗ Could not store in that location");
        return p;
    }
    else if (p == FINGERPRINT_FLASHERR)
    {
        Serial.println("✗ Error writing to flash memory");
        return p;
    }
    else
    {
        Serial.println("✗ Unknown error");
        return p;
    }

    return true;
}
