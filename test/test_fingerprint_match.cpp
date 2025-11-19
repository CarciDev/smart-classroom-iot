/**
 * R503 Fingerprint Sensor - Authentication Test for TTGO LoRa32
 *
 * Tests fingerprint matching with LED ring feedback
 *
 * Pin Configuration for ESP32 (TTGO LoRa32):
 * - RX (Green wire from sensor TX): GPIO 23
 * - TX (White wire to sensor RX): GPIO 0 (BOOT pin)
 *
 * Expected Behavior:
 * 1. Continuously scans for fingerprints
 * 2. Compares against stored templates
 * 3. LED ring shows status:
 *    - Blue breathing: Ready for scan
 *    - Purple solid: Scanning in progress
 *    - Green flash: Match found
 *    - Red flash: No match / error
 * 4. Prints match ID and confidence score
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
    Serial.println("   R503 Fingerprint Matching");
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

    Serial.println("Reading sensor parameters...");
    finger.getParameters();
    Serial.printf("Capacity: %d fingerprints\n", finger.capacity);
    Serial.printf("Security level: %d\n", finger.security_level);
    Serial.printf("Baud rate: %d\n\n", finger.baud_rate);

    finger.getTemplateCount();

    if (finger.templateCount == 0)
    {
        Serial.println("⚠️  Sensor contains NO fingerprints!");
        Serial.println("Please run 'test_fingerprint_enroll' first.\n");
    }
    else
    {
        Serial.printf("✓ Sensor contains %d enrolled fingerprint(s)\n\n", finger.templateCount);
    }

    Serial.println("=================================");
    Serial.println("Waiting for fingerprint scan...");
    Serial.println("=================================\n");

    // Set LED to breathing blue (ready state)
    finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
}

void loop()
{
    getFingerprintID();
    delay(50); // Don't run at full speed
}

uint8_t getFingerprintID()
{
    uint8_t p = finger.getImage();

    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("✓ Image captured");
        // Turn LED solid purple during processing
        finger.LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
        break;

    case FINGERPRINT_NOFINGER:
        // No output - waiting for finger
        return p;

    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        return p;

    case FINGERPRINT_IMAGEFAIL:
        Serial.println("✗ Imaging error");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        return p;

    default:
        Serial.println("✗ Unknown error");
        return p;
    }

    // Convert image to template
    p = finger.image2Tz();
    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("✓ Image converted");
        break;
    case FINGERPRINT_IMAGEMESS:
        Serial.println("✗ Image too messy");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return p;
    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        return p;
    case FINGERPRINT_FEATUREFAIL:
    case FINGERPRINT_INVALIDIMAGE:
        Serial.println("✗ Could not find fingerprint features");
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return p;
    default:
        Serial.println("✗ Unknown error");
        return p;
    }

    // Search for match
    p = finger.fingerSearch();

    if (p == FINGERPRINT_OK)
    {
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.println("✓✓✓ MATCH FOUND! ✓✓✓");
        Serial.printf("ID: #%d\n", finger.fingerID);
        Serial.printf("Confidence: %d\n", finger.confidence);
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

        // Success feedback - purple flash then breathing blue
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_PURPLE, 10);
        delay(2000);
        finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }
    else if (p == FINGERPRINT_PACKETRECIEVEERR)
    {
        Serial.println("✗ Communication error");
        return p;
    }
    else if (p == FINGERPRINT_NOTFOUND)
    {
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.println("✗ NO MATCH FOUND");
        Serial.println("Fingerprint not enrolled");
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

        // Failure feedback - red flash then breathing blue
        finger.LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        finger.LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return p;
    }
    else
    {
        Serial.println("✗ Unknown error");
        return p;
    }

    return finger.fingerID;
}

// Alternative fast search method
int getFingerprintIDez()
{
    uint8_t p = finger.getImage();
    if (p != FINGERPRINT_OK)
        return -1;

    p = finger.image2Tz();
    if (p != FINGERPRINT_OK)
        return -1;

    p = finger.fingerFastSearch();
    if (p != FINGERPRINT_OK)
        return -1;

    // Found match
    Serial.printf("✓ Match! ID #%d (Confidence: %d)\n", finger.fingerID, finger.confidence);
    return finger.fingerID;
}
