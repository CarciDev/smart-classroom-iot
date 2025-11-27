/**
 * FingerprintAuth.cpp
 *
 * Implementation of R503 fingerprint authentication
 */

#include "FingerprintAuth.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

FingerprintAuth::FingerprintAuth(NanoController *nano)
    : finger(nullptr),
      fpSerial(nullptr),
      nano(nano),
      checkInProgress(false),
      lastReconnectAttempt(0),
      authCallback(nullptr)
{
}

// Static member definition
volatile bool FingerprintAuth::fingerDetected = false;

void IRAM_ATTR FingerprintAuth::isrFingerTouch()
{
    fingerDetected = true;
}

FingerprintAuth::~FingerprintAuth()
{
    if (finger)
        delete finger;
    if (fpSerial)
        delete fpSerial;
}

bool FingerprintAuth::begin()
{
    Serial.println("\n=== Initializing R503 Fingerprint Sensor ===");

    // Initialize LittleFS for name storage
    if (LittleFS.begin(true))
    {
        Serial.println("  ✓ LittleFS mounted");
        loadFingerprintNames();
    }
    else
    {
        Serial.println("  ✗ LittleFS mount failed");
    }

    // Initialize Serial ONLY if not already done
    if (!fpSerial)
    {
        Serial.println("  → Creating new HardwareSerial(2)");
        fpSerial = new HardwareSerial(2);
        fpSerial->begin(57600, SERIAL_8N1, FINGERPRINT_RX, FINGERPRINT_TX);
        delay(200); // Give sensor time to boot
        Serial.println("  ✓ Using continuous polling (no interrupt)");
    }
    else
    {
        Serial.println("  ℹ HardwareSerial(2) already initialized, reusing");
    }

    // Try to connect with retries
    for (int i = 0; i < 3; i++)
    {
        if (finger)
            delete finger;
        finger = new Adafruit_Fingerprint(fpSerial);

        if (finger->verifyPassword())
        {
            Serial.println("  ✓ R503 sensor found!");
            finger->getTemplateCount();
            Serial.printf("  ✓ Capacity: %d, Templates: %d\n", finger->capacity, finger->templateCount);

            // Force LED on to prove it's working
            finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
            return true;
        }

        Serial.printf("  ⚠ Attempt %d/3 failed, retrying...\n", i + 1);
        delay(500);
    }

    Serial.println("  ✗ R503 sensor NOT found - check wiring (Green->23, White->0)");
    delete finger;
    finger = nullptr;
    return false;
}

void FingerprintAuth::checkFingerprint(bool passwordVisible)
{
    // Block fingerprint checks during password display
    if (passwordVisible)
        return;

    // Don't check if sensor isn't initialized
    if (!finger)
        return;

    if (checkInProgress)
        return;

    // Simple polling - try to get image
    uint8_t p = finger->getImage();

    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("\n✓ Image captured");
        checkInProgress = true;
        finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
        break;

    case FINGERPRINT_NOFINGER:
        // No finger detected, keep polling
        return;

    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        return;

    case FINGERPRINT_IMAGEFAIL:
        Serial.println("✗ Imaging error");
        return;

    default:
        return;
    }

    // Convert image to template
    p = finger->image2Tz();
    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("✓ Image converted");
        break;
    case FINGERPRINT_IMAGEMESS:
        Serial.println("✗ Image too messy");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        playAuthSound(false);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        checkInProgress = false;
        return;
    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        checkInProgress = false;
        return;
    case FINGERPRINT_FEATUREFAIL:
    case FINGERPRINT_INVALIDIMAGE:
        Serial.println("✗ Could not find fingerprint features");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        playAuthSound(false);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        checkInProgress = false;
        return;
    default:
        Serial.println("✗ Unknown conversion error");
        checkInProgress = false;
        return;
    }

    // Search for match
    p = finger->fingerSearch();

    if (p == FINGERPRINT_OK)
    {
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.println("✓✓✓ MATCH FOUND! ✓✓✓");
        Serial.printf("ID: #%d\n", finger->fingerID);
        Serial.printf("Confidence: %d\n", finger->confidence);
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

        // Success feedback
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_PURPLE, 10);
        playAuthSound(true);

        // Notify callback
        if (authCallback)
        {
            authCallback(true, finger->fingerID, finger->confidence);
        }

        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }
    else if (p == FINGERPRINT_PACKETRECIEVEERR)
    {
        Serial.println("✗ Communication error");
    }
    else if (p == FINGERPRINT_NOTFOUND)
    {
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.println("✗ NO MATCH FOUND");
        Serial.println("Fingerprint not enrolled");
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

        // Failure feedback
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        playAuthSound(false);

        // Notify callback
        if (authCallback)
        {
            authCallback(false, 0, 0);
        }

        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }
    else
    {
        Serial.println("✗ Unknown search error");
    }

    checkInProgress = false;
}

bool FingerprintAuth::enrollFingerprint(uint8_t id, String username)
{
    if (!finger || id == 0 || id > MAX_FINGERPRINTS)
        return false;

    Serial.printf("\n=== Enrolling Fingerprint ID #%d ===\n", id);
    if (username.length() > 0)
    {
        Serial.printf("User: %s\n", username.c_str());
    }

    // First scan - BLUE LED (breathing)
    Serial.println(">>> STEP 1: Place finger on sensor...");
    finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

    // Play enrollment start sound (rising chirp)
    if (nano)
    {
        nano->playBuzzer(800, 100);
        delay(100);
        nano->playBuzzer(1000, 100);
    }

    int p = -1;
    unsigned long lastDebugPrint = 0;
    while (p != FINGERPRINT_OK)
    {
        p = finger->getImage();

        if (p != FINGERPRINT_OK && p != FINGERPRINT_NOFINGER)
        {
            if (millis() - lastDebugPrint > 1000)
            {
                Serial.printf("  (Sensor status: 0x%02X)\n", p);
                lastDebugPrint = millis();
            }
        }
        delay(50);
    }

    Serial.println("✓ First image captured!");
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_BLUE, 1);

    // Step 1 complete sound (single beep)
    if (nano)
    {
        nano->playBuzzer(1200, 150);
    }

    p = finger->image2Tz(1);
    if (p != FINGERPRINT_OK)
    {
        Serial.println("✗ Image conversion failed");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return false;
    }

    // Wait for finger removal - RED LED (solid)
    Serial.println("\n>>> STEP 2: Remove finger...");
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED, 1);

    // Play "remove finger" sound (descending tone)
    if (nano)
    {
        nano->playBuzzer(1000, 100);
        delay(100);
        nano->playBuzzer(800, 100);
    }

    delay(500);

    // Actively wait for finger to be removed
    while (finger->getImage() != FINGERPRINT_NOFINGER)
    {
        delay(50);
    }
    Serial.println("✓ Finger removed");
    finger->LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_RED);

    // Step 2 complete sound (quick beep)
    if (nano)
    {
        nano->playBuzzer(900, 100);
    }

    delay(1000);

    // Second scan - PURPLE LED
    Serial.println("\n>>> STEP 3: Place SAME finger again...");
    finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_PURPLE);

    // Play step 3 sound (rising chirp, higher pitch)
    if (nano)
    {
        nano->playBuzzer(1000, 100);
        delay(100);
        nano->playBuzzer(1200, 100);
    }

    p = -1;
    lastDebugPrint = 0;
    while (p != FINGERPRINT_OK)
    {
        p = finger->getImage();
        if (p != FINGERPRINT_OK && p != FINGERPRINT_NOFINGER)
        {
            if (millis() - lastDebugPrint > 1000)
            {
                Serial.printf("  (Sensor status: 0x%02X)\n", p);
                lastDebugPrint = millis();
            }
        }
        delay(50);
    }

    Serial.println("✓ Second image captured!");
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE, 1);

    // Step 3 complete sound (double beep)
    if (nano)
    {
        nano->playBuzzer(1400, 100);
        delay(100);
        nano->playBuzzer(1400, 100);
    }

    p = finger->image2Tz(2);
    if (p != FINGERPRINT_OK)
    {
        Serial.println("✗ Image conversion failed");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return false;
    }

    // Wait for finger removal before processing
    Serial.println("\n>>> STEP 4: Remove finger (processing)...");
    finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 50, FINGERPRINT_LED_BLUE, 5);

    // Play processing sound (descending tone)
    if (nano)
    {
        nano->playBuzzer(1200, 100);
        delay(100);
        nano->playBuzzer(1000, 100);
    }

    while (finger->getImage() != FINGERPRINT_NOFINGER)
    {
        delay(50);
    }
    Serial.println("✓ Finger removed - Processing...");

    // Create and store model
    Serial.println("\n>>> Creating fingerprint model...");
    p = finger->createModel();
    if (p != FINGERPRINT_OK)
    {
        Serial.println("✗ Model creation failed");
        return false;
    }

    Serial.printf(">>> Storing model in slot #%d...\n", id);
    p = finger->storeModel(id);

    if (p == FINGERPRINT_OK)
    {
        Serial.println("✓ Enrollment complete!");

        // Save username mapping
        if (username.length() > 0)
        {
            fingerprintNames[id] = username;
            saveFingerprintNames();
        }

        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_BLUE, 10);
        playAuthSound(true);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return true;
    }
    else
    {
        Serial.println("✗ Storage failed");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return false;
    }
}

bool FingerprintAuth::deleteFingerprint(uint8_t id)
{
    if (!finger || id == 0 || id > MAX_FINGERPRINTS)
        return false;

    Serial.printf("\n=== Deleting Fingerprint ID #%d ===\n", id);
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);

    uint8_t p = finger->deleteModel(id);

    if (p == FINGERPRINT_OK)
    {
        Serial.println("✓ Fingerprint deleted");

        // Remove from names map
        if (fingerprintNames.count(id))
        {
            fingerprintNames.erase(id);
            saveFingerprintNames();
        }

        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_BLUE, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return true;
    }
    else
    {
        Serial.println("✗ Delete failed");
        finger->LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_RED);
        return false;
    }
}

bool FingerprintAuth::deleteAllFingerprints()
{
    if (!finger)
        return false;

    Serial.println("\n=== Deleting ALL Fingerprints ===");
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);

    if (finger->emptyDatabase() == FINGERPRINT_OK)
    {
        Serial.println("✓✓✓ All fingerprints deleted");
        fingerprintNames.clear();
        saveFingerprintNames();

        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 20);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        playAuthSound(true);
        return true;
    }
    else
    {
        Serial.println("✗ Failed to delete database");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(2000);
        playAuthSound(false);
        return false;
    }
}

String FingerprintAuth::listFingerprints()
{
    if (!finger)
        return "<p>Sensor not initialized</p>";

    Serial.println("\n=== Enrolled Fingerprints ===");
    finger->getTemplateCount();
    Serial.printf("Total enrolled: %d / %d\n", finger->templateCount, finger->capacity);

    if (finger->templateCount == 0)
    {
        return "<p>No fingerprints enrolled.</p>";
    }

    String html = "<table style='width:100%;border-collapse:collapse;'>";
    html += "<tr style='background:#eee;text-align:left;'>";
    html += "<th style='padding:10px;border-bottom:2px solid #ddd;'>ID</th>";
    html += "<th style='padding:10px;border-bottom:2px solid #ddd;'>Student Name</th>";
    html += "<th style='padding:10px;border-bottom:2px solid #ddd;'>Status</th>";
    html += "</tr>";

    int foundCount = 0;
    for (uint8_t id = 1; id <= MAX_FINGERPRINTS; id++)
    {
        // Try to load template (quick check if ID exists)
        uint8_t p = finger->loadModel(id);
        if (p == FINGERPRINT_OK)
        {
            String name = getFingerprintName(id);
            if (name.length() == 0)
                name = "Unknown";

            html += "<tr>";
            html += "<td style='padding:10px;border-bottom:1px solid #eee;'>#" + String(id) + "</td>";
            html += "<td style='padding:10px;border-bottom:1px solid #eee;'><strong>" + name + "</strong></td>";
            html += "<td style='padding:10px;border-bottom:1px solid #eee;color:#4CAF50;'>✓ Enrolled</td>";
            html += "</tr>";

            Serial.printf("  ✓ ID #%d: %s\n", id, name.c_str());
            foundCount++;
        }

        // Only scan every 10 IDs to avoid timeout
        if (id % 10 == 0)
        {
            delay(10);
        }
    }
    html += "</table>";
    html += "<p style='margin-top:15px;'><strong>Total:</strong> " + String(foundCount) + " fingerprints</p>";

    return html;
}

uint8_t FingerprintAuth::getNextAvailableId()
{
    if (!finger)
        return 0;

    // Scan for the first available ID (smallest ID first)
    for (uint8_t id = 1; id <= MAX_FINGERPRINTS; id++)
    {
        uint8_t p = finger->loadModel(id);
        if (p != FINGERPRINT_OK)
        {
            // This ID is available
            Serial.printf("  → Next available ID: %d\n", id);
            return id;
        }
    }

    // All IDs are occupied
    Serial.println("  ✗ All fingerprint slots full!");
    return 0;
}

void FingerprintAuth::loadFingerprintNames()
{
    if (!LittleFS.exists("/fingerprints.json"))
    {
        Serial.println("  ℹ No fingerprint database found");
        return;
    }

    File file = LittleFS.open("/fingerprints.json", "r");
    if (!file)
    {
        Serial.println("  ✗ Failed to open fingerprint database");
        return;
    }

    StaticJsonDocument<4096> doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();

    if (error)
    {
        Serial.println("  ✗ Failed to parse fingerprint database");
        return;
    }

    fingerprintNames.clear();
    JsonObject root = doc.as<JsonObject>();
    for (JsonPair kv : root)
    {
        uint8_t id = atoi(kv.key().c_str());
        String name = kv.value().as<String>();
        fingerprintNames[id] = name;
    }

    Serial.printf("  ✓ Loaded %d fingerprint names\n", fingerprintNames.size());
}

void FingerprintAuth::saveFingerprintNames()
{
    StaticJsonDocument<4096> doc;
    for (auto const &[id, name] : fingerprintNames)
    {
        doc[String(id)] = name;
    }

    File file = LittleFS.open("/fingerprints.json", "w");
    if (!file)
    {
        Serial.println("  ✗ Failed to open fingerprint database for writing");
        return;
    }

    serializeJson(doc, file);
    file.close();
    Serial.println("  ✓ Fingerprint database saved");
}

String FingerprintAuth::getFingerprintName(uint8_t id)
{
    if (fingerprintNames.count(id))
    {
        return fingerprintNames[id];
    }
    return "";
}

void FingerprintAuth::setAuthCallback(void (*callback)(bool, uint8_t, uint8_t))
{
    authCallback = callback;
}

void FingerprintAuth::playAuthSound(bool success)
{
    if (!nano)
        return;

    if (success)
    {
        nano->playBuzzer(1000, 200);
        delay(250);
        nano->playBuzzer(1500, 300);
    }
    else
    {
        nano->playBuzzer(400, 500);
    }
}
