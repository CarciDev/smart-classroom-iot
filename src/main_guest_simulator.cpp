/**
 * Guest Notification Simulator
 *
 * Simulates a guest device sending notifications to the Door Node
 * Tests WARNING and ALERT notification types with LED feedback
 */

#include <Arduino.h>
#include <RadioLib.h>
#include "../include/CommonTypes.h"

// LoRa Pin Configuration (TTGO LoRa32 v1.6.1)
#define LORA_CS 18
#define LORA_DIO0 26
#define LORA_DIO1 33
#define LORA_RST 23

// Built-in LED for visual feedback
#define LED_PIN 2  // Built-in blue LED on TTGO

// LoRa Configuration (must match Door Node P2P settings)
#define LORA_FREQ 915.0      // MHz
#define LORA_BW 125.0        // kHz
#define LORA_SF 9            // Spreading Factor
#define LORA_CR 7            // Coding Rate
#define LORA_SYNC 0x12       // Sync Word
#define LORA_POWER 17        // TX Power in dBm

// Guest Password (matches NOTIFICATION_PASSWORD in NotificationManager.h)
#define GUEST_PASSWORD "secret123"

// Test Configuration
#define TEST_INTERVAL 15000  // 15 seconds between tests
#define LED_BLINK_FAST 100   // Fast blink for ALERT
#define LED_BLINK_SLOW 500   // Slow blink for WARNING

// Global LoRa Radio
SX1276 radio = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);

// Test message counter
int testCounter = 0;

// LED state for blinking
unsigned long lastBlink = 0;
bool ledState = false;

/**
 * Calculate XOR checksum for notification packet
 */
uint8_t calculateChecksum(const NotificationPacket &packet)
{
    uint8_t sum = 0;
    const uint8_t* data = (const uint8_t*)&packet;
    size_t checksumOffset = offsetof(NotificationPacket, checksum);

    for (size_t i = 0; i < checksumOffset; i++)
    {
        sum ^= data[i];
    }

    return sum;
}

/**
 * Create and send a notification packet
 */
bool sendNotification(NotificationType type, const char* message)
{
    Serial.println("\n========================================");
    Serial.printf("📤 SENDING NOTIFICATION #%d\n", testCounter);
    Serial.println("========================================");

    // Create notification packet
    NotificationPacket packet;
    packet.packetType = PKT_TYPE_ALERT;  // Must be 1 for notifications
    packet.notificationType = (uint8_t)type;
    strncpy(packet.password, GUEST_PASSWORD, sizeof(packet.password) - 1);
    packet.password[sizeof(packet.password) - 1] = '\0';
    strncpy(packet.message, message, sizeof(packet.message) - 1);
    packet.message[sizeof(packet.message) - 1] = '\0';
    packet.timestamp = millis();
    packet.checksum = calculateChecksum(packet);

    // Print packet details
    Serial.printf("  Type: %s (%d)\n",
                  type == NOTIF_WARNING ? "⚠️  WARNING" : "🚨 ALERT", type);
    Serial.printf("  Password: %s\n", packet.password);
    Serial.printf("  Message: \"%s\"\n", packet.message);
    Serial.printf("  Timestamp: %lu ms\n", packet.timestamp);
    Serial.printf("  Checksum: 0x%02X\n", packet.checksum);
    Serial.printf("  Packet Size: %d bytes\n", sizeof(NotificationPacket));
    Serial.println("----------------------------------------");

    // Transmit packet
    Serial.print("  [LoRa] Transmitting... ");
    int state = radio.transmit((uint8_t*)&packet, sizeof(NotificationPacket));

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("✅ SUCCESS!");
        Serial.printf("  Data Rate: %.2f kbps\n", radio.getDataRate());
        Serial.printf("  RSSI: %.2f dBm\n", radio.getRSSI());

        // Blink LED based on type
        int blinkCount = (type == NOTIF_ALERT) ? 5 : 3;
        int blinkDelay = (type == NOTIF_ALERT) ? LED_BLINK_FAST : LED_BLINK_SLOW;

        for (int i = 0; i < blinkCount; i++)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(blinkDelay);
            digitalWrite(LED_PIN, LOW);
            delay(blinkDelay);
        }

        return true;
    }
    else
    {
        Serial.printf("❌ FAILED (error code: %d)\n", state);

        // Error LED pattern: 3 quick blinks
        for (int i = 0; i < 3; i++)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(50);
            digitalWrite(LED_PIN, LOW);
            delay(50);
        }

        return false;
    }
}

/**
 * Run test sequence
 */
void runTestSequence()
{
    testCounter++;

    // Test different notification types in sequence
    switch (testCounter % 6)
    {
        case 1:
            Serial.println("\n🧪 TEST 1: WARNING - Noise Level");
            sendNotification(NOTIF_WARNING, "High noise level detected");
            break;

        case 2:
            Serial.println("\n🧪 TEST 2: WARNING - Temperature");
            sendNotification(NOTIF_WARNING, "Temperature exceeds comfort threshold");
            break;

        case 3:
            Serial.println("\n🧪 TEST 3: ALERT - Unauthorized Access");
            sendNotification(NOTIF_ALERT, "Unauthorized access attempt detected!");
            break;

        case 4:
            Serial.println("\n🧪 TEST 4: ALERT - Emergency");
            sendNotification(NOTIF_ALERT, "Emergency situation - immediate attention required");
            break;

        case 5:
            Serial.println("\n🧪 TEST 5: WARNING - Humidity");
            sendNotification(NOTIF_WARNING, "Humidity levels uncomfortable");
            break;

        case 0:  // After 6 cycles, do a duplicate test
            Serial.println("\n🧪 TEST 6: Duplicate Message Test");
            sendNotification(NOTIF_ALERT, "Unauthorized access attempt detected!");
            Serial.println("  ℹ️  This should update existing log on receiver");
            break;
    }

    Serial.println("========================================");
    Serial.printf("⏳ Next test in %d seconds...\n\n", TEST_INTERVAL / 1000);
}

/**
 * Test wrong password (should be rejected)
 */
void testWrongPassword()
{
    Serial.println("\n========================================");
    Serial.println("🧪 SPECIAL TEST: Invalid Password");
    Serial.println("========================================");

    NotificationPacket packet;
    packet.packetType = PKT_TYPE_ALERT;
    packet.notificationType = NOTIF_ALERT;
    strncpy(packet.password, "wrongpass123", sizeof(packet.password) - 1);
    strncpy(packet.message, "This should be rejected", sizeof(packet.message) - 1);
    packet.timestamp = millis();
    packet.checksum = calculateChecksum(packet);

    Serial.println("  ⚠️  Using WRONG password: wrongpass123");
    Serial.println("  Expected: Door Node should reject this");
    Serial.println("----------------------------------------");

    Serial.print("  [LoRa] Transmitting... ");
    int state = radio.transmit((uint8_t*)&packet, sizeof(NotificationPacket));

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("✅ Transmitted (but should be rejected by receiver)");
    }
    else
    {
        Serial.printf("❌ FAILED (error code: %d)\n", state);
    }

    Serial.println("========================================\n");
}

void setup()
{
    // Initialize Serial
    Serial.begin(115200);
    delay(2000);  // Wait for serial monitor

    Serial.println("\n\n");
    Serial.println("╔═══════════════════════════════════════╗");
    Serial.println("║  GUEST NOTIFICATION SIMULATOR v1.0    ║");
    Serial.println("║  TTGO LoRa32 - P2P Mode               ║");
    Serial.println("╚═══════════════════════════════════════╝");
    Serial.println();

    // Initialize LED
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    Serial.println("✅ LED initialized (Pin 2)");

    // Initialize LoRa
    Serial.println("\n🔧 Initializing LoRa Radio...");
    Serial.println("----------------------------------------");
    Serial.printf("  Frequency: %.1f MHz\n", LORA_FREQ);
    Serial.printf("  Bandwidth: %.1f kHz\n", LORA_BW);
    Serial.printf("  Spreading Factor: SF%d\n", LORA_SF);
    Serial.printf("  Coding Rate: 4/%d\n", LORA_CR);
    Serial.printf("  Sync Word: 0x%02X\n", LORA_SYNC);
    Serial.printf("  TX Power: %d dBm\n", LORA_POWER);
    Serial.println("----------------------------------------");

    int state = radio.begin(LORA_FREQ, LORA_BW, LORA_SF, LORA_CR, LORA_SYNC, LORA_POWER);

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("✅ LoRa initialized successfully!");

        // Success pattern: 2 long blinks
        for (int i = 0; i < 2; i++)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(300);
            digitalWrite(LED_PIN, LOW);
            delay(300);
        }
    }
    else
    {
        Serial.printf("❌ LoRa initialization failed (error code: %d)\n", state);
        Serial.println("⚠️  Check wiring and restart device");

        // Error pattern: rapid blinking
        while (true)
        {
            digitalWrite(LED_PIN, HIGH);
            delay(100);
            digitalWrite(LED_PIN, LOW);
            delay(100);
        }
    }

    Serial.println("\n╔═══════════════════════════════════════╗");
    Serial.println("║  SYSTEM READY - STARTING TESTS        ║");
    Serial.println("╚═══════════════════════════════════════╝");
    Serial.println();
    Serial.println("📋 Test Sequence:");
    Serial.println("  1. WARNING - Noise Level");
    Serial.println("  2. WARNING - Temperature");
    Serial.println("  3. ALERT - Unauthorized Access");
    Serial.println("  4. ALERT - Emergency");
    Serial.println("  5. WARNING - Humidity");
    Serial.println("  6. Duplicate Message (ALERT)");
    Serial.println("  [Cycle repeats]\n");
    Serial.println("💡 Watch the Door Node display and LEDs!");
    Serial.println("💡 Blue LED on this device = transmission status\n");

    // Run first test after a short delay
    delay(3000);

    // Optional: Test wrong password first
    Serial.println("🔐 Running authentication test first...\n");
    testWrongPassword();
    delay(2000);

    // Run first notification test
    runTestSequence();
}

void loop()
{
    static unsigned long lastTest = millis();

    // Send next notification after interval
    if (millis() - lastTest >= TEST_INTERVAL)
    {
        lastTest = millis();
        runTestSequence();
    }

    // Idle LED heartbeat (very slow pulse to show it's alive)
    if (millis() - lastBlink >= 2000)
    {
        lastBlink = millis();
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState ? HIGH : LOW);
        delay(50);
        digitalWrite(LED_PIN, LOW);
    }

    // Small delay to prevent watchdog issues
    delay(10);
}
