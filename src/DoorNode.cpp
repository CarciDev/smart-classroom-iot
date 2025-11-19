/**
 * DoorNode.cpp
 *
 * Door Node Implementation
 * Displays room status and authentication on eInk display
 */

#include "DoorNode.h"
#include <LittleFS.h>

// ===== STATIC MEMBERS =====
volatile bool DoorNode::buttonPressed = false;
volatile bool DoorNode::fingerprintDetected = false;
DoorNode *DoorNode::instance = nullptr;

// ===== CONSTRUCTOR & DESTRUCTOR =====

DoorNode::DoorNode()
    : display(nullptr),
      displayMode(MODE_STATUS),
      roomState(STATE_NO_SIGNAL),
      passwordVisible(false),
      passwordDisplayTime(0),
      nanoAvailable(false),
      nanoSerial(nullptr),
      nano(nullptr),
      currentOccupancy(0),
      comfortScore(0),
      comfortLevel("Unknown"),
      temperature(0.0),
      humidity(0.0),
      lastPacketTime(0),
      scheduleCount(0),
      lastDisplayUpdate(0),
      lastLoRaCheck(0),
      lastButtonPress(0),
      lastFingerprintCheck(0),
      fingerprintCheckInProgress(false),
      displayNeedsUpdate(false),
      pendingStatusUpdate(false)
{
    instance = this;
}

DoorNode::~DoorNode()
{
    if (display)
    {
        delete display;
    }
    if (finger)
    {
        delete finger;
    }
    if (nano)
    {
        delete nano;
    }
    if (nanoSerial)
    {
        delete nanoSerial;
    }
}

// ===== INITIALIZATION =====

bool DoorNode::begin()
{
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║        Door Node Initialization        ║");
    Serial.println("╚════════════════════════════════════════╝");

    // Initialize LittleFS
    if (LittleFS.begin(true))
    {
        Serial.println("  ✓ LittleFS mounted");
        loadFingerprintNames();
    }
    else
    {
        Serial.println("  ✗ LittleFS mount failed");
    }

    // Configure GPIO pins
    Serial.println("\n=== Configuring GPIO Pins ===");
    pinMode(STATUS_LED_PIN, OUTPUT);
    pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);
    pinMode(DOOR_SENSOR_PIN, INPUT_PULLUP);
    pinMode(FINGERPRINT_WAKEUP, INPUT); // R503 WAKEUP signal

    digitalWrite(STATUS_LED_PIN, LOW);
    Serial.println("  ✓ GPIO configured");

    // Initialize E-Ink Display
    Serial.println("\n=== Initializing E-Ink Display ===");
    display = new ThinkInk_270_Tricolor_Z70(EPD_MOSI, EPD_SCK, EPD_DC,
                                            EPD_RESET, EPD_CS, SRAM_CS, EPD_BUSY);

    display->begin(THINKINK_TRICOLOR);
    display->clearBuffer();
    Serial.println("  ✓ Display initialized (clearing...)");
    display->display(); // Initial clear (~15 seconds)
    Serial.println("  ✓ Display ready");

    delay(500); // Give display time to fully stabilize after first refresh;

    // Initialize Arduino Nano RTC/RGB/Buzzer Controller
    Serial.println("\n=== Initializing Arduino Nano Controller ===");
    Serial.println("  Wiring: GPIO 21 (RX) ← Nano TX, GPIO 22 (TX) → Nano RX");

    nanoSerial = new HardwareSerial(1);
    nano = new NanoController(nanoSerial);

    if (nano->begin(9600, NANO_RX, NANO_TX))
    {
        Serial.println("  ✓ Arduino Nano connected!");

        // Get current time from Nano's RTC
        char timeStr[32];
        if (nano->getTime(timeStr, sizeof(timeStr)))
        {
            Serial.printf("  ✓ RTC time: %s\n", timeStr);
            nanoAvailable = true;
        }
        else
        {
            Serial.println("  ⚠ Could not get time from Nano RTC");
        }

        // Test RGB LED
        nano->setRGB(0, 255, 0); // Green = success
        delay(300);
        nano->setRGB(0, 0, 0); // Off
    }
    else
    {
        Serial.println("  ❌ Arduino Nano not responding!");
        Serial.println("     Check wiring and ensure Nano firmware is uploaded");
        Serial.println("  ⚠ Continuing without Nano...");
        nanoAvailable = false;
    }

    // Load schedule from file
    Serial.println("\n=== Loading Class Schedule ===");
    if (loadSchedule("/schedule.json"))
    {
        Serial.printf("  ✓ Loaded %d schedule entries\n", scheduleCount);
    }
    else
    {
        Serial.println("  ⚠ No schedule file found, using defaults");
    }

    // Setup interrupts
    Serial.println("\n=== Setting Up Interrupts ===");
    attachInterrupt(digitalPinToInterrupt(MODE_BUTTON_PIN), buttonISR, FALLING);
    Serial.println("  ✓ Button interrupt configured");
    attachInterrupt(digitalPinToInterrupt(FINGERPRINT_WAKEUP), fingerprintWakeupISR, RISING);
    Serial.println("  ✓ Fingerprint WAKEUP interrupt configured (GPIO 34)");

    // Initialize LoRa (stub - disabled)
    Serial.println("\n=== LoRa Radio ===");
    Serial.println("  ⚠ LoRa disabled (enable with #define ENABLE_LORA)");

    // Initialize R503 Fingerprint Sensor
    Serial.println("\n=== Initializing R503 Fingerprint Sensor ===");
    HardwareSerial *fpSerial = new HardwareSerial(2);
    fpSerial->begin(57600, SERIAL_8N1, FINGERPRINT_RX, FINGERPRINT_TX);
    delay(100);

    finger = new Adafruit_Fingerprint(fpSerial);

    if (finger->verifyPassword())
    {
        Serial.println("  ✓ R503 fingerprint sensor found!");
        finger->getParameters();
        Serial.printf("  ✓ Capacity: %d fingerprints\n", finger->capacity);
        Serial.printf("  ✓ Security level: %d\n", finger->security_level);

        finger->getTemplateCount();
        Serial.printf("  ✓ Enrolled fingerprints: %d\n", finger->templateCount);

        // Set LED to breathing blue - ready/idle state
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        Serial.println("  ✓ LED breathing blue (ready)");
    }
    else
    {
        Serial.println("  ⚠ Fingerprint sensor not found");
        Serial.println("     Check wiring on GPIO 23 (RX) and GPIO 0 (TX)");
        delete finger;
        finger = nullptr;
    }

    // Initialize WiFi Station mode
    Serial.println("\n=== Initializing WiFi ===");
    wifiConnected = initWiFi();
    if (wifiConnected)
    {
        Serial.println("  ✓ WiFi connected");
        Serial.printf("  ✓ URL: %s\n", webServerURL.c_str());

        // Initialize web server
        initWebServer();
        Serial.println("  ✓ Web server started");
    }
    else
    {
        Serial.println("  ✗ WiFi failed - web server disabled");
        wifiConnected = false;
    }

    // Set initial state
    displayMode = MODE_PASSWORD;
    passwordVisible = false;
    roomState = STATE_AVAILABLE; // Default to available to avoid "No Signal" on boot

    // Mock data for testing
    currentOccupancy = 5;
    comfortScore = 85;
    temperature = 22.5;
    humidity = 45.0;
    comfortLevel = getComfortLevel(comfortScore);
    lastPacketTime = millis(); // Initialize to now so it's not "old"

    // Initial display update
    Serial.println("\n=== Initial Display Update ===");
    updateDisplay();

    // Ready signal
    Serial.println("\n✓✓✓ Door Node Ready! ✓✓✓\n");

    return true;
}

// Non-blocking continuous fingerprint check (matches test_fingerprint_match.cpp)
void DoorNode::checkFingerprint()
{
    // Block all fingerprint checks during password display (uninterruptible)
    if (passwordVisible)
    {
        return;
    }

    // Don't overlap scans
    if (fingerprintCheckInProgress)
    {
        return;
    }

    // Try to capture image
    uint8_t p = finger->getImage();

    // Handle different capture results
    switch (p)
    {
    case FINGERPRINT_OK:
        Serial.println("\n✓ Image captured");
        fingerprintCheckInProgress = true;
        // Turn LED solid purple during processing
        finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
        break;

    case FINGERPRINT_NOFINGER:
        // No finger detected - this is normal, just return silently
        return;

    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return;

    case FINGERPRINT_IMAGEFAIL:
        Serial.println("✗ Imaging error");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return;

    default:
        Serial.printf("✗ Unknown error: 0x%02X\n", p);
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
        fingerprintCheckInProgress = false;
        return;

    case FINGERPRINT_PACKETRECIEVEERR:
        Serial.println("✗ Communication error");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        fingerprintCheckInProgress = false;
        return;

    case FINGERPRINT_FEATUREFAIL:
    case FINGERPRINT_INVALIDIMAGE:
        Serial.println("✗ Could not find fingerprint features");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        playAuthSound(false);
        delay(1000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        fingerprintCheckInProgress = false;
        return;

    default:
        Serial.printf("✗ Unknown error: 0x%02X\n", p);
        fingerprintCheckInProgress = false;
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
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

        // Success feedback - purple flash
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_PURPLE, 10);
        playAuthSound(true);

        // Update display immediately with password
        Serial.println("📋 Displaying password now (30 second display)");
        displayMode = MODE_PASSWORD;
        passwordVisible = true;
        passwordDisplayTime = millis();

        updateDisplay(); // Blocking call ~15 seconds

        Serial.println("✓ Password displayed - 30 second countdown started");
        Serial.println("⏸️  System locked during password display");

        // Return to breathing blue
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }
    else if (p == FINGERPRINT_PACKETRECIEVEERR)
    {
        Serial.println("✗ Communication error");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }
    else if (p == FINGERPRINT_NOTFOUND)
    {
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.println("✗ NO MATCH FOUND");
        Serial.println("Fingerprint not enrolled");
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

        // Failure feedback - red flash then breathing blue
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        playAuthSound(false);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }
    else
    {
        Serial.printf("✗ Search error: 0x%02X\n", p);
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
    }

    fingerprintCheckInProgress = false;
}

// ===== MAIN UPDATE LOOP =====

void DoorNode::update()
{
    unsigned long now = millis();

    // Handle web server requests (always responsive)
    if (wifiConnected && webServer)
    {
        webServer->handleClient();
    }

    // Check for fingerprint (will be blocked during password display)
    if (finger != nullptr)
    {
        checkFingerprint();
    }

    // Check if password display duration has expired
    if (passwordVisible)
    {
        unsigned long elapsed = now - passwordDisplayTime;

        if (elapsed >= PASSWORD_DISPLAY_DURATION)
        {
            Serial.println("\n⏱️  Password display duration expired (30s)");
            Serial.println("🔄 Switching back to STATUS mode");

            passwordVisible = false;
            displayMode = MODE_STATUS;
            displayNeedsUpdate = true;

            // Process any pending status updates from LoRa
            if (pendingStatusUpdate)
            {
                Serial.println("📦 Processing queued LoRa data");
                pendingStatusUpdate = false;
            }
        }
    }

    // Timer-based display update (only in STATUS mode)
    // Password mode handles its own display immediately in checkFingerprint()
    if (displayMode == MODE_STATUS && !passwordVisible)
    {
        if (displayNeedsUpdate || (now - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL))
        {
            Serial.println("\n🔄 STATUS display update");
            updateDisplay();
            lastDisplayUpdate = now;
            displayNeedsUpdate = false;
        }
    }

    // Check LoRa messages (stub)
    if (now - lastLoRaCheck >= LORA_CHECK_INTERVAL)
    {
        lastLoRaCheck = now;
        // checkLoRaMessages();  // Enable when LoRa ready

        // Mock data update to prevent "No Signal" during testing
        lastPacketTime = now;
        roomState = determineRoomState(); // Re-evaluate state
    }

    // Update LED based on room state (always active)
    updateStatusLED();
}

// ===== DISPLAY CONTROL =====

void DoorNode::showPassword()
{
    displayMode = MODE_PASSWORD;
    passwordVisible = true;
    passwordDisplayTime = millis();
    updateDisplay();
}

void DoorNode::showStatus()
{
    displayMode = MODE_STATUS;
    passwordVisible = false;
    updateDisplay();
}

void DoorNode::updateDisplay()
{
    Serial.println("  🖥️  Updating display...");

    display->clearBuffer();

    if (displayMode == MODE_PASSWORD && passwordVisible)
    {
        displayPasswordMode();
    }
    else
    {
        displayStatusMode();
    }

    display->display(); // Blocking ~15 seconds
    Serial.println("  ✓ Display updated");
}

// ===== DISPLAY MODES =====

void DoorNode::displayPasswordMode()
{
    Serial.println("  📋 Rendering: PASSWORD mode");

    // === HEADER ===
    display->setTextSize(1);
    display->setTextColor(EPD_RED);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(ROOM_ID, 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 5, 4);
    display->print(ROOM_ID);

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    centerText("DOOR ACCESS", 4, 1, EPD_BLACK);

    // Divider line
    display->drawLine(0, 15, 264, 15, EPD_BLACK);

    // === LARGE PIN CODE (centered) ===
    display->setTextSize(4);
    display->setTextColor(EPD_BLACK);
    centerText(DEFAULT_PIN, 32, 4, EPD_BLACK);

    // Label below PIN
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    centerText("Room Access Code", 70, 1, EPD_BLACK);

    // === COUNTDOWN TIMER ===
    unsigned long elapsed = millis() - passwordDisplayTime;
    unsigned long remaining = (elapsed < PASSWORD_DISPLAY_DURATION) ? (PASSWORD_DISPLAY_DURATION - elapsed) : 0;
    int secondsLeft = remaining / 1000;

    display->setTextSize(1);
    display->setTextColor(EPD_RED);
    char countdown[32];
    snprintf(countdown, sizeof(countdown), "Clears in %ds", secondsLeft);
    centerText(countdown, 84, 1, EPD_RED);

    // Divider line
    display->drawLine(0, 96, 264, 96, EPD_BLACK);

    // === QR CODE SECTION ===
    if (wifiConnected)
    {
        // Label above QR
        display->setTextSize(1);
        display->setTextColor(EPD_BLACK);
        centerText("Web Portal Access", 104, 1, EPD_BLACK);

        // Draw QR code centered
        // QR code will be ~87x87 pixels (29 modules × 3px each)
        int qrX = (264 - 87) / 2; // Center horizontally
        int qrY = 116;
        drawQRCode(qrX, qrY, webServerURL.c_str());

        // URL below QR code
        display->setTextSize(1);
        display->setTextColor(EPD_BLACK);
        String ipText;
        if (WiFi.getMode() == WIFI_STA && WiFi.status() == WL_CONNECTED)
        {
            ipText = WiFi.localIP().toString();
        }
        else
        {
            ipText = "[DISCONNECTED]";
        }
        centerText(ipText.c_str(), 210, 1, EPD_BLACK);
    }
    else
    {
        display->setTextSize(2);
        display->setTextColor(EPD_RED);
        centerText("WiFi Offline", 130, 2, EPD_RED);
    }
}

void DoorNode::displayStatusMode()
{
    Serial.println("  📋 Rendering: STATUS mode");

    drawHeader();
    drawOccupancyGrid();
    drawComfortInfo();
    drawNextClass();

    // Draw QR code for web access (bottom right corner, within bounds)
    if (wifiConnected)
    {
        // Position QR code: display is 264x176, QR is ~66px (33 modules * 2px)
        // Place at x=185 (264-66-13 margin), y=100 (above footer at 172)
        drawQRCode(185, 100, webServerURL.c_str());

        // Label above QR code
        display->setTextSize(1);
        display->setTextColor(EPD_BLACK);
        display->setCursor(194, 92);
        display->print("WEB");
    }
    drawFooter();
}

void DoorNode::drawHeader()
{
    // Room ID (top right, red)
    display->setTextSize(1);
    display->setTextColor(EPD_RED);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(ROOM_ID, 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 5, 4);
    display->print(ROOM_ID);

    // Title (centered)
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    centerText("ROOM STATUS", 4, 1, EPD_BLACK);

    // Divider line
    display->drawLine(0, 15, 264, 15, EPD_BLACK);
}

void DoorNode::drawOccupancyGrid()
{
    // === OCCUPANCY - Large centered ===
    int yPos = 28;

    // Label
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    centerText("OCCUPANCY", yPos, 1, EPD_BLACK);

    // Large occupancy number
    display->setTextSize(3);
    display->setTextColor(EPD_BLACK);
    char occStr[16];
    snprintf(occStr, sizeof(occStr), "%d/%d", currentOccupancy, MAX_OCCUPANCY);
    centerText(occStr, yPos + 12, 3, EPD_BLACK);

    // === COMFORT SCORE - Below occupancy ===
    yPos = 68;

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    centerText("COMFORT LEVEL", yPos, 1, EPD_BLACK);

    // Comfort score number and status
    display->setTextSize(2);
    if (comfortScore >= 80)
    {
        display->setTextColor(EPD_BLACK);
    }
    else if (comfortScore >= 60)
    {
        display->setTextColor(EPD_BLACK);
    }
    else
    {
        display->setTextColor(EPD_RED);
    }

    char comfortStr[32];
    snprintf(comfortStr, sizeof(comfortStr), "%d - %s", comfortScore, comfortLevel.c_str());
    centerText(comfortStr, yPos + 12, 2, comfortScore < 60 ? EPD_RED : EPD_BLACK);
}

void DoorNode::drawComfortInfo()
{
    // Divider
    display->drawLine(0, 102, 264, 102, EPD_BLACK);

    // === ENVIRONMENTAL DATA - 2 columns ===
    int yPos = 110;

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);

    // Temperature (left)
    display->setCursor(20, yPos);
    display->print("TEMP");
    display->setTextSize(2);
    display->setCursor(20, yPos + 10);
    display->print(temperature, 1);
    display->setTextSize(1);
    display->setCursor(20 + 48, yPos + 16);
    display->print("C");

    // Humidity (right)
    display->setTextSize(1);
    display->setCursor(150, yPos);
    display->print("HUMIDITY");
    display->setTextSize(2);
    display->setCursor(150, yPos + 10);
    display->print(humidity, 0);
    display->setTextSize(1);
    display->setCursor(150 + 30, yPos + 16);
    display->print("%");
}

void DoorNode::drawNextClass()
{
    // Divider
    display->drawLine(0, 140, 264, 140, EPD_BLACK);

    // === NEXT CLASS / MESSAGE ===
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    display->setCursor(10, 148);
    display->print("NEXT CLASS");

    // Get next class info
    char nextClass[128];
    getNextClass(nextClass, sizeof(nextClass));

    display->setTextSize(1);
    display->setCursor(10, 160);
    display->print(nextClass);
}

void DoorNode::drawFooter()
{
    // === FOOTER with status ===
    display->drawLine(0, 172, 264, 172, EPD_BLACK);

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);

    // Door status (left)
    display->setCursor(10, 180);
    bool doorOpen = digitalRead(DOOR_SENSOR_PIN) == LOW; // Active LOW
    display->print(doorOpen ? "[DOOR: OPEN]" : "[DOOR: CLOSED]");

    // Data age (right)
    unsigned long dataAge = (millis() - lastPacketTime) / 1000;
    char ageStr[32];
    if (lastPacketTime == 0)
    {
        snprintf(ageStr, sizeof(ageStr), "Mock Data");
    }
    else if (dataAge < 60)
    {
        snprintf(ageStr, sizeof(ageStr), "Updated %lus ago", dataAge);
    }
    else
    {
        snprintf(ageStr, sizeof(ageStr), "Updated %lum ago", dataAge / 60);
    }

    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(ageStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 10, 180);
    display->print(ageStr);
}

// ===== SCHEDULE MANAGEMENT =====

bool DoorNode::loadSchedule(const char *filename)
{
    // Mock schedule for testing (in production, load from SPIFFS/LittleFS)
    scheduleCount = 3;

    // Monday 9:00 AM - Software Engineering
    schedule[0].dayOfWeek = 1;
    schedule[0].hour = 9;
    schedule[0].minute = 0;
    schedule[0].duration = 90;
    strcpy(schedule[0].courseName, "SOEN 422 - Embedded Systems");
    strcpy(schedule[0].instructor, "Dr. Smith");

    // Monday 2:00 PM - Computer Networks
    schedule[1].dayOfWeek = 1;
    schedule[1].hour = 14;
    schedule[1].minute = 0;
    schedule[1].duration = 75;
    strcpy(schedule[1].courseName, "COMP 445 - Networks");
    strcpy(schedule[1].instructor, "Prof. Johnson");

    // Wednesday 10:30 AM - Database Systems
    schedule[2].dayOfWeek = 3;
    schedule[2].hour = 10;
    schedule[2].minute = 30;
    schedule[2].duration = 90;
    strcpy(schedule[2].courseName, "COMP 353 - Databases");
    strcpy(schedule[2].instructor, "Dr. Lee");

    Serial.println("  ⚠ Using mock schedule (file loading not implemented)");
    return true;
}

void DoorNode::getNextClass(char *buffer, size_t bufferSize)
{
    if (!nanoAvailable || scheduleCount == 0)
    {
        snprintf(buffer, bufferSize, "09:00 - SOEN 422 Lab");
        return;
    }

    // Get time from Nano
    char timeStr[32];
    if (!nano->getTime(timeStr, sizeof(timeStr)))
    {
        snprintf(buffer, bufferSize, "No RTC data");
        return;
    }

    // Parse time: "YYYY-MM-DD HH:MM:SS"
    int year, month, day, hour, minute, second;
    if (sscanf(timeStr, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6)
    {
        snprintf(buffer, bufferSize, "Invalid time");
        return;
    }

    uint8_t currentDay = 1; // Simplified - assume Monday
    uint16_t currentMinutes = hour * 60 + minute;

    // Find next class
    ScheduleEntry *nextClass = nullptr;
    int minDiff = INT_MAX;

    for (int i = 0; i < scheduleCount; i++)
    {
        int dayDiff = schedule[i].dayOfWeek - currentDay;
        if (dayDiff < 0)
            dayDiff += 7; // Next week

        int totalMinutesDiff = dayDiff * 24 * 60 + (schedule[i].hour * 60 + schedule[i].minute) - currentMinutes;

        if (totalMinutesDiff > 0 && totalMinutesDiff < minDiff)
        {
            minDiff = totalMinutesDiff;
            nextClass = &schedule[i];
        }
    }

    if (nextClass)
    {
        snprintf(buffer, bufferSize, "%02d:%02d - %s",
                 nextClass->hour, nextClass->minute, nextClass->courseName);
    }
    else
    {
        snprintf(buffer, bufferSize, "No upcoming classes");
    }
}

// ===== LORA COMMUNICATION (STUB) =====

void DoorNode::checkLoRaMessages()
{
    // #ifdef ENABLE_LORA
    //   int state = radio->receive(buffer, sizeof(WeatherPacket));
    //   if (state == RADIOLIB_ERR_NONE) {
    //     WeatherPacket packet;
    //     memcpy(&packet, buffer, sizeof(WeatherPacket));
    //     if (validatePacket(packet)) {
    //       processWeatherPacket(packet);
    //     }
    //   }
    // #endif
}

void DoorNode::processWeatherPacket(WeatherPacket &packet)
{
    Serial.println("📦 Received Weather Station packet");

    // Update internal state
    currentOccupancy = packet.motionCount > 0 ? random(5, 15) : 0;
    comfortScore = packet.comfortScore;
    temperature = packet.temperature;
    humidity = packet.humidity;
    lastPacketTime = millis();

    comfortLevel = getComfortLevel(comfortScore);
    roomState = determineRoomState();

    Serial.printf("  Occupancy: %d, Comfort: %d, Temp: %.1f°C\n",
                  currentOccupancy, comfortScore, temperature);

    // Queue update if password is displaying
    if (passwordVisible)
    {
        Serial.println("  ⏸️  Display update queued (password showing)");
        pendingStatusUpdate = true;
    }
    else
    {
        // Trigger display update on next cycle
        displayNeedsUpdate = true;
    }
}

// ===== UTILITY METHODS =====

void DoorNode::drawQRCode(int16_t x, int16_t y, const char *url)
{
    // Generate actual scannable QR code
    QRCode qrcode;

    // Allocate buffer for QR code data
    // Version 3 can hold up to 84 alphanumeric characters
    uint8_t qrcodeData[qrcode_getBufferSize(3)];

    // Generate QR code for the URL
    qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, url);

    // Calculate module size (each QR module = multiple pixels)
    int moduleSize = 2; // 2x2 pixels per QR module (smaller, fits better)
    int qrSize = qrcode.size * moduleSize;

    // Draw white background
    display->fillRect(x - 2, y - 2, qrSize + 4, qrSize + 4, EPD_WHITE);

    // Draw RED border for visibility
    display->drawRect(x - 2, y - 2, qrSize + 4, qrSize + 4, EPD_RED);

    // Render the QR code modules in BLACK
    for (uint8_t row = 0; row < qrcode.size; row++)
    {
        for (uint8_t col = 0; col < qrcode.size; col++)
        {
            // Check if this module should be black
            if (qrcode_getModule(&qrcode, col, row))
            {
                // Draw a filled rectangle for this module
                display->fillRect(
                    x + col * moduleSize,
                    y + row * moduleSize,
                    moduleSize,
                    moduleSize,
                    EPD_BLACK);
            }
        }
    }

    Serial.printf("  ✓ QR Code generated: %dx%d modules (%dx%d pixels)\n",
                  qrcode.size, qrcode.size, qrSize, qrSize);
    Serial.printf("  ✓ URL: %s\n", url);
}

void DoorNode::centerText(const char *text, int16_t y, uint8_t textSize, uint16_t color)
{
    int16_t x1, y1;
    uint16_t w, h;

    display->setTextSize(textSize);
    display->setTextColor(color);
    display->getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

    int16_t x = (264 - w) / 2; // Center on 264px width
    display->setCursor(x, y);
    display->print(text);
}

String DoorNode::formatTime(const char *timeStr)
{
    // timeStr format from Nano: "YYYY-MM-DD HH:MM:SS"
    // Extract just the time portion
    if (strlen(timeStr) >= 19)
    {
        return String(timeStr + 11); // Skip to HH:MM:SS
    }
    return String(timeStr);
}

String DoorNode::getComfortLevel(uint8_t score)
{
    if (score >= 85)
        return "Excellent";
    if (score >= 70)
        return "Good";
    if (score >= 50)
        return "Fair";
    return "Poor";
}

RoomState DoorNode::determineRoomState()
{
    unsigned long age = millis() - lastPacketTime;

    if (age > 300000 || lastPacketTime == 0)
        return STATE_NO_SIGNAL; // >5 min old or no data

    if (currentOccupancy == 0)
        return STATE_AVAILABLE;

    if (comfortScore < 50)
        return STATE_ALERT; // Poor conditions

    if (comfortScore < 70)
        return STATE_WARNING; // Fair conditions

    // Check if class is in session
    if (nanoAvailable && nano)
    {
        char timeStr[32];
        if (nano->getTime(timeStr, sizeof(timeStr)))
        {
            // Parse time from Nano: "YYYY-MM-DD HH:MM:SS"
            int year, month, day, hour, minute, second;
            if (sscanf(timeStr, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second) == 6)
            {
                uint16_t currentMinutes = hour * 60 + minute;
                // Day of week calculation (simplified - would need proper implementation)
                uint8_t currentDay = 1; // Assume Monday for now

                for (int i = 0; i < scheduleCount; i++)
                {
                    if (schedule[i].dayOfWeek == currentDay)
                    {
                        uint16_t classStart = schedule[i].hour * 60 + schedule[i].minute;
                        uint16_t classEnd = classStart + schedule[i].duration;

                        if (currentMinutes >= classStart && currentMinutes < classEnd)
                        {
                            return STATE_IN_SESSION;
                        }
                    }
                }
            }
        }
    }

    return STATE_AVAILABLE; // Occupied but comfortable
}

void DoorNode::updateStatusLED()
{
    if (!nanoAvailable || !nano)
        return;

    static unsigned long lastBlink = 0;
    static bool ledState = false;

    switch (roomState)
    {
    case STATE_AVAILABLE:
        nano->setRGB(0, 0, 255); // Blue - Available
        break;

    case STATE_IN_SESSION:
        nano->setRGB(128, 0, 128); // Purple - In session
        break;

    case STATE_WARNING:
        // Slow blink yellow for warning
        if (millis() - lastBlink > 1000)
        {
            ledState = !ledState;
            if (ledState)
                nano->setRGB(255, 255, 0); // Yellow
            else
                nano->setRGB(0, 0, 0); // Off
            lastBlink = millis();
        }
        break;

    case STATE_ALERT:
        // Fast blink red for alert
        if (millis() - lastBlink > 250)
        {
            ledState = !ledState;
            if (ledState)
                nano->setRGB(255, 0, 0); // Red
            else
                nano->setRGB(0, 0, 0); // Off
            lastBlink = millis();
        }
        break;

    case STATE_NO_SIGNAL:
        nano->setRGB(0, 0, 0); // Off
        break;
    }
}

void DoorNode::playAuthSound(bool success)
{
    if (!nanoAvailable || !nano)
        return;

    if (success)
    {
        // Success chirp (higher pitch, short)
        nano->playBuzzer(2000, 100);
        delay(150);
        nano->playBuzzer(2500, 100);
    }
    else
    {
        // Error buzz (lower pitch, longer)
        nano->playBuzzer(500, 200);
        delay(250);
        nano->playBuzzer(400, 200);
    }
}

uint8_t DoorNode::calculateChecksum(WeatherPacket &packet)
{
    uint8_t checksum = 0;
    uint8_t *data = (uint8_t *)&packet;
    size_t size = sizeof(WeatherPacket) - 1; // Exclude checksum field

    for (size_t i = 0; i < size; i++)
    {
        checksum ^= data[i];
    }

    return checksum;
}

bool DoorNode::validatePacket(WeatherPacket &packet)
{
    return packet.checksum == calculateChecksum(packet);
}

// ===== FINGERPRINT AUTHENTICATION =====

bool DoorNode::enrollFingerprint(uint8_t id, String username)
{
    if (!finger)
    {
        Serial.println("✗ Fingerprint sensor not initialized");
        return false;
    }

    if (id == 0 || id > MAX_FINGERPRINTS)
    {
        Serial.printf("✗ Invalid fingerprint ID: %d (must be 1-%d)\n", id, MAX_FINGERPRINTS);
        return false;
    }

    Serial.printf("\n=== Enrolling Fingerprint ID #%d ===\n", id);
    if (username.length() > 0)
    {
        Serial.printf("User: %s\n", username.c_str());
    }

    int p = -1;

    // First scan
    Serial.println(">>> Place finger on sensor...");
    finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

    while (p != FINGERPRINT_OK)
    {
        p = finger->getImage();
        if (p == FINGERPRINT_OK)
        {
            Serial.println("✓ Image captured!");
            finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_BLUE);
        }
        else if (p != FINGERPRINT_NOFINGER)
        {
            Serial.println("✗ Image capture error");
            finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
            delay(2000);
            return false;
        }
        delay(50);
    }

    // Convert first image
    p = finger->image2Tz(1);
    if (p != FINGERPRINT_OK)
    {
        Serial.println("✗ Image conversion failed");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(2000);
        return false;
    }
    Serial.println("✓ Image converted to template");

    Serial.println("\n>>> Remove finger...");
    finger->LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_RED);
    delay(2000);

    p = 0;
    while (p != FINGERPRINT_NOFINGER)
    {
        p = finger->getImage();
    }

    // Second scan
    Serial.println("\n>>> Place SAME finger again...");
    finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_PURPLE);

    p = -1;
    while (p != FINGERPRINT_OK)
    {
        p = finger->getImage();
        if (p == FINGERPRINT_OK)
        {
            Serial.println("✓ Image captured!");
            finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
        }
        else if (p != FINGERPRINT_NOFINGER)
        {
            Serial.println("✗ Image capture error");
            return false;
        }
        delay(50);
    }

    // Convert second image
    p = finger->image2Tz(2);
    if (p != FINGERPRINT_OK)
    {
        Serial.println("✗ Image conversion failed");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(2000);
        return false;
    }
    Serial.println("✓ Image converted to template");

    // Create model
    Serial.println("\n>>> Creating fingerprint model...");
    p = finger->createModel();
    if (p == FINGERPRINT_OK)
    {
        Serial.println("✓ Fingerprints matched!");
    }
    else if (p == FINGERPRINT_ENROLLMISMATCH)
    {
        Serial.println("✗ Fingerprints did not match - try again");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        return false;
    }
    else
    {
        Serial.println("✗ Model creation failed");
        return false;
    }

    // Store model
    Serial.printf(">>> Storing model in slot #%d...\n", id);
    p = finger->storeModel(id);
    if (p == FINGERPRINT_OK)
    {
        Serial.printf("✓✓✓ Fingerprint enrolled successfully as ID #%d\n", id);

        // Save username mapping
        if (username.length() > 0)
        {
            fingerprintNames[id] = username;
            saveFingerprintNames();
        }

        finger->LEDcontrol(FINGERPRINT_LED_GRADUAL_ON, 200, FINGERPRINT_LED_PURPLE);
        delay(1500);
        finger->LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_BLUE);
        playAuthSound(true);
        return true;
    }
    else
    {
        Serial.printf("✗ Storage failed (error: 0x%02X)\n", p);
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(2000);
        playAuthSound(false);
        return false;
    }
}

int DoorNode::authenticateFingerprint()
{
    if (!finger)
    {
        Serial.println("✗ Fingerprint sensor not initialized");
        return -1;
    }

    Serial.println("\n=== Authenticating Fingerprint ===");

    uint8_t p = -1;

    Serial.println(">>> Waiting for finger...");
    finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

    // Wait for finger (with timeout)
    unsigned long startTime = millis();
    while (p != FINGERPRINT_OK && (millis() - startTime < FINGERPRINT_TIMEOUT))
    {
        p = finger->getImage();
        delay(50);
    }

    if (p == FINGERPRINT_OK)
    {
        Serial.println("✓ Image captured");
        finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE);
    }
    else
    {
        Serial.println("✗ Timeout - no finger detected");
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return -1;
    }

    // Convert image
    p = finger->image2Tz();
    if (p != FINGERPRINT_OK)
    {
        Serial.println("✗ Image conversion failed");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        playAuthSound(false);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return -1;
    }
    Serial.println("✓ Image converted");

    // Search for match
    p = finger->fingerSearch();

    if (p == FINGERPRINT_OK)
    {
        // Validate confidence score
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.printf("Match candidate: ID #%d\n", finger->fingerID);
        Serial.printf("Confidence: %d\n", finger->confidence);

        if (finger->confidence >= FINGERPRINT_MIN_CONFIDENCE)
        {
            Serial.println("✓✓✓ AUTHENTICATED! ✓✓✓");
            Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

            // Success: Solid purple for 2 seconds
            finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_PURPLE, 0);
            playAuthSound(true);
            delay(2000);
            finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

            // Auto-display password on successful authentication
            Serial.println(">>> Auto-displaying password on e-ink");
            showPassword();
            updateDisplay();

            return finger->fingerID;
        }
        else
        {
            Serial.println("✗ REJECTED: Confidence too low");
            Serial.printf("  Required: %d | Received: %d\n", FINGERPRINT_MIN_CONFIDENCE, finger->confidence);
            Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

            // Failure: Flash red
            finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
            playAuthSound(false);
            delay(2000);
            finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

            return -1;
        }
    }
    else if (p == FINGERPRINT_NOTFOUND)
    {
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
        Serial.println("✗ NO MATCH FOUND");
        Serial.println("Fingerprint not in database");
        Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");

        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        playAuthSound(false);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);

        return -1;
    }
    else
    {
        Serial.println("✗ Search error");
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        playAuthSound(false);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
        return -1;
    }
}

bool DoorNode::deleteFingerprint(uint8_t id)
{
    if (!finger)
    {
        Serial.println("✗ Fingerprint sensor not initialized");
        return false;
    }

    if (id == 0 || id > MAX_FINGERPRINTS)
    {
        Serial.printf("✗ Invalid fingerprint ID: %d (must be 1-%d)\n", id, MAX_FINGERPRINTS);
        return false;
    }

    Serial.printf("\n=== Deleting Fingerprint ID #%d ===\n", id);
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);

    uint8_t p = finger->deleteModel(id);

    if (p == FINGERPRINT_OK)
    {
        Serial.printf("✓✓✓ Fingerprint ID #%d deleted successfully\n", id);

        // Remove from names map
        if (fingerprintNames.count(id))
        {
            fingerprintNames.erase(id);
            saveFingerprintNames();
        }

        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 10);
        delay(2000);
        finger->LEDcontrol(FINGERPRINT_LED_OFF, 0, FINGERPRINT_LED_RED);
        playAuthSound(true);
        return true;
    }
    else
    {
        Serial.printf("✗ Deletion failed (error code: 0x%02X)\n", p);
        finger->LEDcontrol(FINGERPRINT_LED_FLASHING, 25, FINGERPRINT_LED_RED, 5);
        delay(2000);
        playAuthSound(false);
        return false;
    }
}

bool DoorNode::deleteAllFingerprints()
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

String DoorNode::listFingerprints()
{
    if (!finger)
    {
        return "<p>Sensor not initialized</p>";
    }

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

void DoorNode::loadFingerprintNames()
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

void DoorNode::saveFingerprintNames()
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

String DoorNode::getFingerprintName(uint8_t id)
{
    if (fingerprintNames.count(id))
    {
        return fingerprintNames[id];
    }
    return "";
}

uint8_t DoorNode::getFingerprintEnroll(uint8_t id)
{
    // This is a helper that wraps enrollFingerprint()
    return enrollFingerprint(id) ? FINGERPRINT_OK : FINGERPRINT_PACKETRECIEVEERR;
}

uint8_t DoorNode::getFingerprintID()
{
    // This is a helper that wraps authenticateFingerprint()
    int result = authenticateFingerprint();
    return (result >= 0) ? FINGERPRINT_OK : FINGERPRINT_NOTFOUND;
}

// ===== WIFI & WEB SERVER =====

bool DoorNode::initWiFi()
{
    // Try Station mode first (connect to existing network)
    Serial.println("  \u2192 Attempting Station mode...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_STATION_SSID, WIFI_STATION_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) // 10 seconds timeout
    {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("\n  \u2713 Connected to WiFi network!");
        Serial.printf("  \u2713 SSID: %s\n", WIFI_STATION_SSID);
        Serial.printf("  \u2713 IP: %s\n", WiFi.localIP().toString().c_str());
        webServerURL = "http://" + WiFi.localIP().toString();
        return true;
    }

    // Fallback to AP mode if station fails
    Serial.println("\n  \u26a0 Station mode failed, starting AP mode...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
    delay(100);

    IPAddress IP = WiFi.softAPIP();
    webServerURL = "http://" + IP.toString();
    Serial.println("  ✓ AP mode started (fallback)");

    return true; // AP always succeeds
}

void DoorNode::initWebServer()
{
    webServer = new WebServer(WEB_SERVER_PORT);

    // Route handlers
    webServer->on("/", HTTP_GET, [this]()
                  { this->handleRoot(); });
    webServer->on("/login", HTTP_POST, [this]()
                  { this->handleLogin(); });
    webServer->on("/toggle", HTTP_POST, [this]()
                  { this->handleTogglePassword(); });
    webServer->on("/enroll", HTTP_POST, [this]()
                  { this->handleEnrollFingerprint(); });
    webServer->on("/delete", HTTP_POST, [this]()
                  { this->handleDeleteFingerprint(); });
    webServer->on("/list", HTTP_GET, [this]()
                  { this->handleListFingerprints(); });
    webServer->onNotFound([this]()
                          { this->handleNotFound(); });

    webServer->begin();
}

void DoorNode::handleRoot()
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<meta http-equiv='refresh' content='10'>";
    html += "<title>Door Node - " + String(ROOM_ID) + "</title>";
    html += "<style>";
    html += "body{font-family:Arial;margin:20px;background:#f0f0f0;}";
    html += ".container{max-width:600px;margin:auto;background:white;padding:20px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1);}";
    html += "h1{color:#333;text-align:center;}";
    html += "h2{color:#666;text-align:center;}";
    html += "h3{color:#2196F3;border-bottom:2px solid #2196F3;padding-bottom:5px;}";
    html += ".status{padding:15px;margin:10px 0;border-radius:5px;text-align:center;font-size:18px;font-weight:bold;}";
    html += ".available{background:#4CAF50;color:white;}";
    html += ".in-session{background:#9C27B0;color:white;}";
    html += ".warning{background:#FF9800;color:white;}";
    html += ".alert{background:#F44336;color:white;}";
    html += "button{width:100%;padding:15px;margin:10px 0;border:none;border-radius:5px;font-size:16px;cursor:pointer;font-weight:bold;transition:all 0.3s;}";
    html += "button:hover{transform:translateY(-2px);box-shadow:0 4px 8px rgba(0,0,0,0.2);}";
    html += ".btn-password{background:#2196F3;color:white;font-size:18px;}";
    html += ".btn-enroll{background:#4CAF50;color:white;animation:pulse-green 2s infinite;}";
    html += ".btn-delete{background:#F44336;color:white;animation:pulse-red 2s infinite;}";
    html += ".btn-list{background:#9C27B0;color:white;}";
    html += ".btn-primary{background:#2196F3;color:white;}";
    html += "@keyframes pulse-green{0%,100%{box-shadow:0 0 0 0 rgba(76,175,80,0.7);}50%{box-shadow:0 0 0 10px rgba(76,175,80,0);}}";
    html += "@keyframes pulse-red{0%,100%{box-shadow:0 0 0 0 rgba(244,67,54,0.7);}50%{box-shadow:0 0 0 10px rgba(244,67,54,0);}}";
    html += "input{width:100%;padding:12px;margin:5px 0;border:1px solid #ddd;border-radius:5px;box-sizing:border-box;font-size:16px;}";
    html += ".info{background:#E3F2FD;padding:15px;border-radius:5px;margin:10px 0;}";
    html += ".info p{margin:8px 0;}";
    html += ".badge{display:inline-block;padding:5px 10px;border-radius:3px;font-size:12px;font-weight:bold;margin-left:10px;}";
    html += ".badge-admin{background:#F44336;color:white;}";
    html += ".badge-student{background:#4CAF50;color:white;}";
    html += ".section{background:#f9f9f9;padding:15px;border-radius:5px;margin:15px 0;border:2px solid #ddd;}";
    html += "</style></head><body>";
    html += "<div class='container'>";
    html += "<h1>🚪 Door Node</h1>";
    html += "<h2>Room " + String(ROOM_ID) + "</h2>";

    // Room status
    String statusClass = "available";
    String statusText = "Available";
    switch (roomState)
    {
    case STATE_IN_SESSION:
        statusClass = "in-session";
        statusText = "Class in Session";
        break;
    case STATE_WARNING:
        statusClass = "warning";
        statusText = "Warning";
        break;
    case STATE_ALERT:
        statusClass = "alert";
        statusText = "Alert";
        break;
    case STATE_NO_SIGNAL:
        statusClass = "alert";
        statusText = "No Signal";
        break;
    }
    html += "<div class='status " + statusClass + "'>" + statusText + "</div>";

    // Room info
    html += "<div class='info'>";
    html += "<p><strong>Occupancy:</strong> " + String(currentOccupancy) + "/" + String(MAX_OCCUPANCY) + "</p>";
    html += "<p><strong>Comfort Score:</strong> " + String(comfortScore) + "% (" + comfortLevel + ")</p>";
    html += "<p><strong>Temperature:</strong> " + String(temperature, 1) + "°C</p>";
    html += "<p><strong>Humidity:</strong> " + String(humidity, 1) + "%</p>";

    // Get next class from Nano
    char nextClass[64];
    getNextClass(nextClass, sizeof(nextClass));
    html += "<p><strong>Next Class:</strong> " + String(nextClass) + "</p>";
    html += "</div>";

    // Authentication section
    if (!checkAuthentication())
    {
        html += "<h3>🔐 Login Required</h3>";
        html += "<form action='/login' method='POST'>";
        html += "<input type='text' name='username' placeholder='Username (student ID or admin)' required>";
        html += "<input type='password' name='password' placeholder='Password' required>";
        html += "<button type='submit' class='btn-primary'>Login</button>";
        html += "</form>";
        html += "<p style='text-align:center;color:#666;font-size:14px;margin-top:15px;'>";
        html += "Students: Use your ID to view password<br>";
        html += "Admin: Manage fingerprints";
        html += "</p>";
    }
    else
    {
        bool admin = isAdmin();
        html += "<h3>✅ Authenticated";
        if (admin)
        {
            html += "<span class='badge badge-admin'>ADMIN</span>";
        }
        else
        {
            html += "<span class='badge badge-student'>STUDENT</span>";
        }
        html += "</h3>";

        // PASSWORD DISPLAY - Available to all authenticated users
        html += "<div class='section'>";
        html += "<h3>🔑 Room Access</h3>";
        html += "<form action='/toggle' method='POST'>";
        html += "<button type='submit' class='btn-password'>📱 View Password on Display</button>";
        html += "</form>";
        html += "<p style='text-align:center;color:#666;font-size:14px;margin-top:10px;'>";
        html += "Password displays on e-ink for 30 seconds";
        html += "</p>";
        html += "</div>";

        // FINGERPRINT MANAGEMENT - Admin only
        if (admin)
        {
            html += "<div class='section' style='border-color:#F44336;'>";
            html += "<h3>👆 Fingerprint Management <span class='badge badge-admin'>ADMIN ONLY</span></h3>";

            // Enroll
            html += "<form action='/enroll' method='POST'>";
            html += "<input type='text' name='username' placeholder='Student Name/ID' required>";
            html += "<input type='number' name='id' placeholder='Fingerprint Slot (1-127)' min='1' max='127' required>";
            html += "<button type='submit' class='btn-enroll'>➕ Enroll New Fingerprint</button>";
            html += "</form>";
            html += "<p style='text-align:center;color:#4CAF50;font-size:13px;margin:5px 0;'>➡️ LED will turn BLUE - place finger on sensor</p>";

            // Delete
            html += "<form action='/delete' method='POST' style='margin-top:20px;'>";
            html += "<input type='number' name='id' placeholder='Fingerprint Slot to Delete (1-127)' min='1' max='127' required>";
            html += "<button type='submit' class='btn-delete'>❌ Delete Fingerprint</button>";
            html += "</form>";
            html += "<p style='text-align:center;color:#F44336;font-size:13px;margin:5px 0;'>➡️ LED will turn RED during deletion</p>";

            // List
            html += "<a href='/list'><button class='btn-list' style='margin-top:20px;'>📜 List All Fingerprints</button></a>";
            html += "</div>";
        }
    }

    html += "</div></body></html>";

    webServer->send(200, "text/html", html);
}

void DoorNode::handleLogin()
{
    String username = webServer->arg("username");
    String password = webServer->arg("password");

    if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD)
    {
        webServer->sendHeader("Set-Cookie", "auth=admin; Path=/");
        webServer->sendHeader("Location", "/");
        webServer->sendHeader("Cache-Control", "no-cache");
        webServer->send(302, "text/plain", "");
        Serial.println("✓ Admin logged in");
    }
    else if (username.length() > 0 && password.length() > 0)
    {
        // Any other valid credentials = student access
        webServer->sendHeader("Set-Cookie", "auth=student; Path=/");
        webServer->sendHeader("Location", "/");
        webServer->sendHeader("Cache-Control", "no-cache");
        webServer->send(302, "text/plain", "");
        Serial.printf("✓ Student logged in: %s\n", username.c_str());
    }
    else
    {
        String html = "<html><body><h1>Login Failed</h1>";
        html += "<p>Invalid credentials</p>";
        html += "<a href='/'>Back</a></body></html>";
        webServer->send(401, "text/html", html);
        Serial.println("✗ Login failed");
    }
}

void DoorNode::handleTogglePassword()
{
    if (!checkAuthentication())
    {
        webServer->send(401, "text/plain", "Unauthorized");
        return;
    }

    togglePasswordMode(!passwordVisible);
    webServer->sendHeader("Location", "/");
    webServer->sendHeader("Cache-Control", "no-cache");
    webServer->send(302, "text/plain", "");
    Serial.printf("Password display toggled: %s\n", passwordVisible ? "ON" : "OFF");
}

void DoorNode::handleEnrollFingerprint()
{
    if (!isAdmin())
    {
        webServer->send(403, "text/plain", "Admin access required");
        return;
    }

    if (!webServer->hasArg("id") || !webServer->hasArg("username"))
    {
        webServer->send(400, "text/plain", "Missing ID or username parameter");
        return;
    }

    uint8_t id = webServer->arg("id").toInt();
    String username = webServer->arg("username");

    String html = "<html><head>";
    html += "<meta http-equiv='refresh' content='15;url=/'>";
    html += "<style>body{font-family:Arial;text-align:center;padding:50px;background:#E3F2FD;}";
    html += "h1{color:#4CAF50;animation:pulse 2s infinite;}";
    html += "@keyframes pulse{0%,100%{opacity:1;}50%{opacity:0.5;}}";
    html += ".status{font-size:24px;margin:20px;padding:20px;background:white;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1);}";
    html += "</style></head><body>";
    html += "<h1>👆 Enrolling Fingerprint</h1>";
    html += "<div class='status'>";
    html += "<p><strong>Student:</strong> " + username + "</p>";
    html += "<p><strong>Slot ID:</strong> #" + String(id) + "</p>";
    html += "<p style='color:#2196F3;font-size:20px;margin-top:30px;'>💡 LED is BLUE - Place finger on sensor NOW</p>";
    html += "<p style='color:#666;'>Follow LED instructions:</p>";
    html += "<p>🔵 Breathing Blue = Ready</p>";
    html += "<p>🟣 Solid Purple = Scanning</p>";
    html += "<p>🟢 Green Flash = Success</p>";
    html += "<p>🔴 Red Flash = Error/Retry</p>";
    html += "</div>";
    html += "<p>Redirecting in 15 seconds...</p>";
    html += "</body></html>";

    webServer->send(200, "text/html", html);

    // Enroll in background with LED feedback
    Serial.printf("\n=== Web Enrollment Request ===\n");
    Serial.printf("Student: %s\n", username.c_str());
    Serial.printf("Slot ID: %d\n", id);
    bool success = enrollFingerprint(id);
    Serial.printf("%s Fingerprint enrollment for %s (ID %d)\n",
                  success ? "✓" : "✗", username.c_str(), id);
}

void DoorNode::handleDeleteFingerprint()
{
    if (!isAdmin())
    {
        webServer->send(403, "text/plain", "Admin access required");
        return;
    }

    if (!webServer->hasArg("id"))
    {
        webServer->send(400, "text/plain", "Missing ID parameter");
        return;
    }

    uint8_t id = webServer->arg("id").toInt();

    Serial.printf("\n=== Web Deletion Request ===\n");
    Serial.printf("Deleting Slot ID: %d\n", id);

    // Set LED red during deletion
    finger->LEDcontrol(FINGERPRINT_LED_ON, 0, FINGERPRINT_LED_RED);

    bool success = deleteFingerprint(id);

    String html = "<html><head>";
    html += "<meta http-equiv='refresh' content='3;url=/'>";
    html += "<style>body{font-family:Arial;text-align:center;padding:50px;background:" + String(success ? "#E8F5E9" : "#FFEBEE") + ";}";
    html += "h1{color:" + String(success ? "#4CAF50" : "#F44336") + ";}";
    html += ".status{font-size:20px;margin:20px;padding:20px;background:white;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1);}";
    html += "</style></head><body>";
    html += "<h1>" + String(success ? "✓✓✓" : "✗✗✗") + " Fingerprint #" + String(id) + "</h1>";
    html += "<div class='status'>";
    html += "<p>" + String(success ? "Deleted successfully" : "Delete failed") + "</p>";
    html += "<p style='color:#666;margin-top:20px;'>🔴 LED turned RED during deletion</p>";
    html += "</div>";
    html += "<p>Redirecting in 3 seconds...</p>";
    html += "</body></html>";

    webServer->send(200, "text/html", html);

    // Return LED to breathing blue
    delay(1000);
    finger->LEDcontrol(FINGERPRINT_LED_BREATHING, 100, FINGERPRINT_LED_BLUE);
}

void DoorNode::handleListFingerprints()
{
    if (!isAdmin())
    {
        webServer->send(403, "text/plain", "Admin access required");
        return;
    }

    String html = "<html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<title>Fingerprint List</title>";
    html += "<style>body{font-family:Arial;padding:20px;background:#f0f0f0;}";
    html += ".container{max-width:600px;margin:auto;background:white;padding:20px;border-radius:10px;}";
    html += "h1{color:#9C27B0;}";
    html += "pre{background:#f5f5f5;padding:15px;border-radius:5px;overflow-x:auto;}";
    html += "a{color:#2196F3;text-decoration:none;font-weight:bold;}";
    html += "</style></head><body>";
    html += "<div class='container'>";
    html += "<h1>📜 Enrolled Fingerprints</h1>";
    html += "<pre>";

    // Capture list output
    listFingerprints();

    html += "</pre>";
    html += "<a href='/'>← Back to Dashboard</a>";
    html += "</div></body></html>";

    webServer->send(200, "text/html", html);
}

void DoorNode::handleNotFound()
{
    webServer->send(404, "text/plain", "404: Not Found");
}

bool DoorNode::checkAuthentication()
{
    String cookie = webServer->header("Cookie");
    return cookie.indexOf("auth=") >= 0;
}

bool DoorNode::isAdmin()
{
    String cookie = webServer->header("Cookie");
    return cookie.indexOf("auth=admin") >= 0;
}

void DoorNode::togglePasswordMode(bool show)
{
    unsigned long now = millis();

    if (passwordVisible)
    {
        Serial.println("🌐 Web: Toggle ignored - password display in progress");
        return;
    }

    if (show)
    {
        displayMode = MODE_PASSWORD;
        passwordVisible = true;
        passwordDisplayTime = now;

        Serial.println("🌐 Web: Displaying password (30 second display)");
        updateDisplay(); // Immediate update
        Serial.println("✓ Password displayed via web request");
    }
    else
    {
        displayMode = MODE_STATUS;
        passwordVisible = false;
        displayNeedsUpdate = true;
        Serial.println("🌐 Web: Switching to status display");
    }
}

String DoorNode::generateQRCode()
{
    // In production, this would generate actual QR code data
    // For now, return URL
    return webServerURL;
}

// ===== INTERRUPT HANDLERS (unused - kept for compatibility) =====

void IRAM_ATTR DoorNode::buttonISR()
{
    // No physical button - web interface only
}

void IRAM_ATTR DoorNode::fingerprintWakeupISR()
{
    // Not used - continuous polling instead
}
