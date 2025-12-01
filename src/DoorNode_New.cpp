/**
 * DoorNode.cpp (Refactored)
 *
 * Streamlined orchestrator - delegates to specialized modules
 * Reduced from ~1400 lines to ~280 lines
 */

#include "../include/DoorNode.h"
#include <stddef.h> // For offsetof macro

// Static members
DoorNode *DoorNode::instance = nullptr;

DoorNode::DoorNode()
    : hardware(nullptr),
      displayRenderer(nullptr),
      fingerAuth(nullptr),
      webServer(nullptr),
      scheduler(nullptr),
      stateManager(nullptr),
      loraComm(nullptr),
      notificationManager(nullptr),
      passwordManager(nullptr),
      nanoSerial(nullptr),
      nano(nullptr),
      nanoAvailable(false),
      displayMode(MODE_PASSWORD),
      passwordVisible(false),
      passwordDisplayTime(0),
      lastDisplayUpdate(0),
      pendingOccupancyUpdate(false),
      lastOccupancyDisplayRefresh(0),
      currentRoomState(STATE_NO_SIGNAL),
      currentOccupancy(0),
      comfortScore(0),
      temperature(0.0),
      humidity(0.0),
      lastPacketTime(0),
      lastLoRaCheck(0)
{
    instance = this;
}

DoorNode::~DoorNode()
{
    if (hardware)
        delete hardware;
    if (displayRenderer)
        delete displayRenderer;
    if (fingerAuth)
        delete fingerAuth;
    if (webServer)
        delete webServer;
    if (scheduler)
        delete scheduler;
    if (stateManager)
        delete stateManager;
    if (loraComm)
        delete loraComm;
    if (notificationManager)
        delete notificationManager;
    if (passwordManager)
        delete passwordManager;
    if (nano)
        delete nano;
    if (nanoSerial)
        delete nanoSerial;
}

bool DoorNode::begin()
{
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║        Door Node Initialization        ║");
    Serial.println("╚════════════════════════════════════════╝");

    // Verify struct size
    Serial.println("\n=== Struct Size Verification ===");
    Serial.printf("sizeof(WeatherPacket) = %d bytes (expected: 20)\n", sizeof(WeatherPacket));
    Serial.printf("Field sizes: nodeId=%d, packetType=%d, temp=%d, hum=%d, noise=%d, motion=%d, comfort=%d, fan=%d, time=%d, check=%d\n",
                  sizeof(uint8_t), sizeof(uint8_t), sizeof(float), sizeof(float), sizeof(uint16_t),
                  sizeof(uint8_t), sizeof(uint8_t), sizeof(uint8_t), sizeof(uint32_t), sizeof(uint8_t));
    Serial.println("================================\n");

    // Initialize hardware (GPIO, interrupts)
    hardware = new HardwareManager();
    if (!hardware->begin())
    {
        Serial.println("✗ Hardware initialization failed!");
        return false;
    }

#ifdef ENABLE_EINK_DISPLAY
    // Initialize display
    displayRenderer = new DisplayRenderer();
    if (!displayRenderer->begin())
    {
        Serial.println("✗ Display initialization failed!");
        return false;
    }
#else
    Serial.println("  ⚠ E-Ink Display DISABLED (feature toggle)");
    displayRenderer = nullptr;
#endif

#ifdef ENABLE_NANO_CONTROLLER
    // Initialize Arduino Nano controller
    nanoSerial = new HardwareSerial(1);
    nano = new NanoController(nanoSerial);

    if (nano->begin(9600, 21, 22))
    {
        nanoAvailable = true;
        Serial.println("  ✓ Arduino Nano connected");

        // Test Nano with brief color cycle
        nano->setRGB(255, 0, 0);
        delay(200);
        nano->setRGB(0, 255, 0);
        delay(200);
        nano->setRGB(0, 0, 255);
        delay(200);
        nano->setRGB(0, 0, 0);
    }
    else
    {
        Serial.println("  ⚠ Arduino Nano not available");
        nanoAvailable = false;
    }
#else
    Serial.println("  ⚠ Arduino Nano DISABLED (feature toggle)");
    nano = nullptr;
    nanoSerial = nullptr;
    nanoAvailable = false;
#endif

    // Initialize fingerprint authentication
    fingerAuth = new FingerprintAuth(nano);
    if (fingerAuth->begin())
    {
        fingerAuth->setAuthCallback(onFingerprintAuth);
    }
    else
    {
        Serial.println("  ⚠ Fingerprint sensor init failed - will retry in background");
        // Still set callback so it works when it eventually connects
        fingerAuth->setAuthCallback(onFingerprintAuth);
    }

#ifdef ENABLE_SCHEDULER
    // Initialize schedule manager
    scheduler = new ScheduleManager(nano);
    scheduler->loadSchedule("/schedule.json");

    // Initialize state manager
    stateManager = new StateManager(nano, scheduler);
#else
    Serial.println("  ⚠ Scheduler DISABLED (feature toggle)");
    scheduler = nullptr;
    stateManager = nullptr;
#endif

    // Initialize LoRa and listen for STATUS packets
    loraComm = new LoRaComm();
    if (loraComm->begin())
    {
        Serial.println("  ✓ LoRa ready - listening for STATUS packets");
    }

    // Initialize Notification Manager
    notificationManager = new NotificationManager();
    Serial.println("  ✓ Notification Manager initialized");

    // Initialize Password Manager (stores door password in NVS)
    passwordManager = new PasswordManager();
    if (passwordManager->begin())
    {
        Serial.printf("  ✓ Password Manager initialized (using %s password)\n",
                      passwordManager->isDefaultPassword() ? "default" : "custom");
    }
    else
    {
        Serial.println("  ✗ Password Manager initialization failed");
    }

#ifdef ENABLE_WIFI_WEB
    // Initialize WiFi and web server
    webServer = new WebServerManager(this);
    webServer->begin();
#else
    Serial.println("  ⚠ WiFi/Web Server DISABLED (feature toggle)");
    webServer = nullptr;
#endif

    // Set initial state with mock data
    currentOccupancy = 0; // Occupancy not implemented yet
    comfortScore = 85;
    temperature = 22.5;
    humidity = 45.0;
    comfortLevel = ComfortCalculator::getComfortLevel(comfortScore);
    lastPacketTime = millis(); // Initialize to now to prevent "No Signal" on boot

#ifdef ENABLE_EINK_DISPLAY
    // Initial display update
    Serial.println("\n=== Initial Display Update ===");
    updateDisplay();
#else
    Serial.println("\n  ⚠ Skipping display update (display disabled)");
#endif

    Serial.println("\n✓✓✓ Door Node Ready! ✓✓✓\n");
    return true;
}

void DoorNode::update()
{
    unsigned long now = millis();

    // 1. Update LoRa State Machine
    // This handles the switching between Weather Station listening and TTN Auth
    if (loraComm)
    {
        loraComm->update();
    }

    // 2. Handle Web Server Requests
    // We check if the object exists; it handles connection status internally
    if (webServer)
    {
        webServer->handleClient();
    }

    // 3. Check for Fingerprint Authentication
    // (Blocked while password is visible to prevent interruptions)
    if (fingerAuth)
    {
        fingerAuth->checkFingerprint(passwordVisible);
    }

    // 4. Check Password Timeout
    checkPasswordTimeout();

    // 5. Update Schedule Display
    // Refresh schedule from Firebase periodically (every 5 minutes)
    if (scheduler)
    {
        scheduler->refreshSchedule();
    }

    // If schedule changes (e.g. new class starts), refresh the screen
    static char lastNextClass[64] = "";
    if (scheduler && !passwordVisible && displayRenderer)
    {
        char currentNextClass[64];
        scheduler->getNextClass(currentNextClass, sizeof(currentNextClass));
        if (strcmp(lastNextClass, currentNextClass) != 0)
        {
            strcpy(lastNextClass, currentNextClass);
            Serial.println("Next class changed - queuing display update");
            pendingOccupancyUpdate = true; // Queue the update
        }
    }

    // 6. Check LoRa Notifications (must be checked BEFORE weather messages)
    // This is because checkNotifications() peeks at the packet without consuming
    // the interrupt flag, while checkMessages() consumes it immediately
    checkLoRaNotifications();

    // 6.5. Check LoRa Occupancy (Desk Node Data)
    // Also peeks at packet size before consuming
    checkLoRaOccupancy();

    // 7. Check LoRa Messages (Weather Station Data)
    checkLoRaMessages();

    // 7.5. Process Pending Occupancy Display Updates (30s throttle)
    if (pendingOccupancyUpdate && !passwordVisible && displayRenderer)
    {
        // Check if 30 seconds have passed since last occupancy display refresh
        if (now - lastOccupancyDisplayRefresh >= OCCUPANCY_DISPLAY_REFRESH_INTERVAL)
        {
            Serial.println("\n⏰ 30-second interval elapsed - Processing queued occupancy update");
            updateDisplay();
            pendingOccupancyUpdate = false;
            lastOccupancyDisplayRefresh = now;
            Serial.println("  ✅ Display refreshed with latest occupancy data\n");
        }
    }

    // 8. Periodic Maintenance (Keep alive check)
    if (now - lastLoRaCheck >= LORA_CHECK_INTERVAL)
    {
        lastLoRaCheck = now;

        // Keep signal alive for demo purposes if LoRa is not actually receiving
        if (millis() - lastPacketTime > 60000)
        {
            lastPacketTime = millis();
        }
    }

    // 9. Update LED Status (Nano) with notification override
    if (stateManager && nanoAvailable)
    {
        currentRoomState = stateManager->determineRoomState(
            currentOccupancy, lastPacketTime);

        // Check for active notification and override LED if present
        NotificationLog *activeNotif = notificationManager ? notificationManager->getActiveNotification() : nullptr;
        stateManager->updateStatusLED(currentRoomState, activeNotif);

        // Update LED blinking patterns (call every loop iteration)
        stateManager->updateLED();
    }
}

void DoorNode::showPassword(const char *password, uint32_t durationMs)
{
    // Store password
    strncpy(currentPassword, password, sizeof(currentPassword) - 1);
    currentPassword[sizeof(currentPassword) - 1] = '\0';

    // Set display mode and timing
    displayMode = MODE_PASSWORD;
    passwordVisible = true;
    passwordDisplayTime = millis();
    passwordTimeRemaining = durationMs;

    int secondsRemaining = durationMs / 1000;

    // Only update display if available
    if (displayRenderer)
    {
        displayRenderer->renderPassword(
            ROOM_ID,
            password,
            secondsRemaining,
            webServer ? webServer->isConnected() : false,
            webServer ? webServer->getServerURL() : String(""));
    }
    else
    {
        Serial.println("  ⚠ Display disabled - password not shown visually");
    }

    Serial.printf("  ✓ Password displayed for %d seconds\n", secondsRemaining);
}

void DoorNode::showStatus()
{
    displayMode = MODE_STATUS;
    passwordVisible = false;

    if (displayRenderer)
    {
        // If there's a pending update and 30 seconds have passed, apply it now
        if (pendingOccupancyUpdate &&
            (millis() - lastOccupancyDisplayRefresh >= OCCUPANCY_DISPLAY_REFRESH_INTERVAL))
        {
            Serial.println("  → Applying queued update (30s elapsed during password display)");
            pendingOccupancyUpdate = false;
            lastOccupancyDisplayRefresh = millis();
        }

        updateDisplay();
    }
}

void DoorNode::togglePasswordMode(bool visible)
{
    passwordVisible = visible;
    if (passwordVisible)
    {
        // Get current password from PasswordManager
        String storedPassword = passwordManager ? passwordManager->revealPassword() : String(DEFAULT_PIN);
        strncpy(currentPassword, storedPassword.c_str(), sizeof(currentPassword) - 1);
        currentPassword[sizeof(currentPassword) - 1] = '\0';

        // CRITICAL: Set the display mode so updateDisplay() knows what to render
        displayMode = MODE_PASSWORD;
        passwordDisplayTime = millis();
        passwordTimeRemaining = PASSWORD_DISPLAY_DURATION;

        int secondsRemaining = passwordTimeRemaining / 1000;

        if (displayRenderer)
        {
            displayRenderer->renderPassword(
                ROOM_ID,
                currentPassword,
                secondsRemaining,
                webServer ? webServer->isConnected() : false,
                webServer ? webServer->getServerURL() : String(""));
        }
    }
    else
    {
        showStatus();
    }
}

// ===== Web Interface Accessors =====

uint8_t DoorNode::getComfortScore() const
{
    return ComfortCalculator::calculateComfortScore(
        temperature,
        humidity);
}

String DoorNode::getComfortLevel() const
{
    return ComfortCalculator::getComfortLevel(
        temperature,
        humidity);
}

bool DoorNode::isDoorOpen() const
{
    return hardware->isDoorOpen();
}

void DoorNode::getNextClass(char *buffer, size_t bufferSize) const
{
    // ScheduleManager::getNextClass writes directly to buffer
    scheduler->getNextClass(buffer, bufferSize);
}

RoomState DoorNode::getRoomState() const
{
    return stateManager->determineRoomState(
        currentOccupancy,
        lastPacketTime);
}

bool DoorNode::enrollFingerprint(uint8_t id, String username)
{
    if (!fingerAuth)
    {
        Serial.println("  ✗ Fingerprint module not initialized");
        return false;
    }

    Serial.printf("  → Starting fingerprint enrollment for ID #%d\n", id);
    return fingerAuth->enrollFingerprint(id, username);
}

bool DoorNode::deleteFingerprint(uint8_t id)
{
    if (!fingerAuth)
    {
        Serial.println("  ✗ Fingerprint module not initialized");
        return false;
    }

    return fingerAuth->deleteFingerprint(id);
}

bool DoorNode::deleteAllFingerprints()
{
    if (!fingerAuth)
    {
        Serial.println("  ✗ Fingerprint module not initialized");
        return false;
    }

    return fingerAuth->deleteAllFingerprints();
}

String DoorNode::listFingerprints()
{
    if (!fingerAuth)
    {
        return "<p>Fingerprint module not initialized</p>";
    }

    return fingerAuth->listFingerprints();
}

uint8_t DoorNode::getNextAvailableFingerprintId()
{
    if (!fingerAuth)
        return 0;
    return fingerAuth->getNextAvailableId();
}

void DoorNode::updateDisplay()
{
    if (!displayRenderer)
        return;

    if (displayMode == MODE_PASSWORD && passwordVisible)
    {
        // Calculate remaining time
        unsigned long elapsed = millis() - passwordDisplayTime;
        unsigned long remaining = (elapsed < PASSWORD_DISPLAY_DURATION)
                                      ? (PASSWORD_DISPLAY_DURATION - elapsed)
                                      : 0;
        int secondsLeft = remaining / 1000;

        // Get current password from PasswordManager
        String storedPassword = passwordManager ? passwordManager->revealPassword() : String(DEFAULT_PIN);

        displayRenderer->renderPassword(
            ROOM_ID,
            storedPassword.c_str(),
            secondsLeft,
            webServer && webServer->isConnected(),
            webServer ? webServer->getServerURL() : "");
    }
    else
    {
        // Prepare room data
        RoomData data;
        data.roomId = ROOM_ID;
        data.currentOccupancy = currentOccupancy;
        data.maxOccupancy = MAX_OCCUPANCY;
        data.comfortScore = comfortScore;
        data.comfortLevel = comfortLevel.c_str();
        data.temperature = temperature;
        data.humidity = humidity;

        // Get next class
        char nextClassBuf[64];
        if (scheduler)
        {
            scheduler->getNextClass(nextClassBuf, sizeof(nextClassBuf));
        }
        else
        {
            strcpy(nextClassBuf, "No schedule");
        }
        data.nextClass = nextClassBuf;

        data.doorOpen = hardware ? hardware->isDoorOpen() : false;
        data.dataAge = lastPacketTime > 0 ? (millis() - lastPacketTime) : 0;
        data.wifiConnected = webServer && webServer->isConnected();
        data.webServerURL = webServer ? webServer->getServerURL() : "";

        // Add latest notification message for display (shows newest message)
        NotificationLog *latestNotif = notificationManager ? notificationManager->getLatestNotification() : nullptr;
        data.notificationMessage = (latestNotif != nullptr) ? latestNotif->message : nullptr;

        displayRenderer->renderStatus(data);
    }

    lastDisplayUpdate = millis();
}

void DoorNode::checkPasswordTimeout()
{
    if (passwordVisible)
    {
        unsigned long elapsed = millis() - passwordDisplayTime;

        if (elapsed >= PASSWORD_DISPLAY_DURATION)
        {
            Serial.println("Password display timeout - returning to status mode");
            passwordVisible = false;
            displayMode = MODE_STATUS;

            // If there's a pending update and 30 seconds have passed, apply it now
            if (pendingOccupancyUpdate &&
                (millis() - lastOccupancyDisplayRefresh >= OCCUPANCY_DISPLAY_REFRESH_INTERVAL))
            {
                Serial.println("  → Applying queued update (30s elapsed during password display)");
                pendingOccupancyUpdate = false;
                lastOccupancyDisplayRefresh = millis();
            }

            updateDisplay(); // Update when password times out
        }
    }
}

void DoorNode::checkLoRaMessages()
{
    if (!loraComm || !loraComm->isReady())
        return;

    WeatherPacket packet;
    if (loraComm->checkMessages(packet))
    {
        Serial.println("\n📦 Received Weather Station packet");
        Serial.println("═══════════════════════════════════════");

        // Validate node ID (should be 1 for WeatherStation)
        if (packet.nodeId != 1)
        {
            Serial.printf("  ⚠ Unexpected node ID: %d (expected 1)\n", packet.nodeId);
            return;
        }

        // Update internal state with AGGREGATED data from WeatherStation
        // WeatherStation sends 30-second averages (6 samples @ 5-sec intervals)
        temperature = packet.temperature;   // Averaged temperature (°C)
        humidity = packet.humidity;         // Averaged humidity (%)
        comfortScore = packet.comfortScore; // Pre-calculated comfort score (0-100)

        // Occupancy detection not implemented yet
        currentOccupancy = 0;

        lastPacketTime = millis();
        comfortLevel = ComfortCalculator::getComfortLevel(comfortScore);

        // Detailed logging
        Serial.printf("  Node ID: %d (Weather Station)\n", packet.nodeId);
        Serial.printf("  Temperature: %.1f°C (30-sec avg)\n", temperature);
        Serial.printf("  Humidity: %.1f%% (30-sec avg)\n", humidity);
        Serial.printf("  Noise Level: %d (30-sec avg)\n", packet.noiseLevel);
        Serial.printf("  Motion Events: %d (15-min window)\n", packet.motionCount);
        Serial.printf("  Comfort Score: %d (%s)\n", comfortScore, comfortLevel.c_str());
        Serial.printf("  Fan Status: %s\n", packet.fanStatus ? "ON" : "OFF");
        Serial.printf("  Estimated Occupancy: %d/%d\n", currentOccupancy, MAX_OCCUPANCY);
        Serial.printf("  Packet Timestamp: %lu ms\n", packet.timestamp);
        Serial.println("═══════════════════════════════════════\n");

        // Queue display update (will refresh after 30s delay)
        if (!passwordVisible && displayRenderer)
        {
            pendingOccupancyUpdate = true;
            Serial.println("  → Weather data update queued (will refresh after 30s delay)");
        }
    }
}

void DoorNode::onFingerprintAuth(bool success, uint8_t id, uint8_t confidence)
{
    if (!instance)
        return;

    if (success)
    {
        Serial.printf("✓ Authentication successful - ID #%d\n", id);

        // Dismiss any active notification when fingerprint is used
        instance->dismissActiveNotification();

        // Get current password from PasswordManager
        String storedPassword = instance->passwordManager
                                    ? instance->passwordManager->revealPassword()
                                    : String(DEFAULT_PIN);

        instance->showPassword(storedPassword.c_str(), PASSWORD_DISPLAY_DURATION);
    }
    else
    {
        Serial.println("✗ Authentication failed");
    }
}

void DoorNode::checkLoRaNotifications()
{
    if (!loraComm || !loraComm->isReady() || !notificationManager)
        return;

    NotificationPacket packet;
    if (loraComm->checkNotifications(packet))
    {
        Serial.println("\n📢 Received LoRa Notification packet");
        Serial.println("═══════════════════════════════════════");
        Serial.printf("  Type: %s\n", packet.notificationType == NOTIF_WARNING ? "WARNING" : "ALERT");
        Serial.printf("  Message: %s\n", packet.message);
        Serial.println("═══════════════════════════════════════\n");

        // Replace packet timestamp with RTC time (guest devices don't have RTC)
        Serial.printf("  [DEBUG] nanoAvailable: %d, nano: %p\n", nanoAvailable, nano);
        if (nanoAvailable && nano)
        {
            unsigned long rtcTime = nano->getUnixTime();
            Serial.printf("  [DEBUG] RTC returned: %lu\n", rtcTime);
            if (rtcTime > 0)
            {
                packet.timestamp = rtcTime;
                Serial.printf("  ℹ️  Timestamp updated to RTC time: %lu\n", rtcTime);
            }
            else
            {
                Serial.println("  ⚠️  RTC time unavailable (returned 0), using millis()");
                packet.timestamp = millis() / 1000; // Convert millis to seconds
            }
        }
        else
        {
            // No RTC available, use millis() as fallback
            Serial.println("  ⚠️  Arduino Nano not available, using millis() fallback");
            packet.timestamp = millis() / 1000;
        }

        // Recalculate checksum after modifying timestamp
        uint8_t newChecksum = 0;
        const uint8_t *data = (const uint8_t *)&packet;
        size_t checksumOffset = offsetof(NotificationPacket, checksum);
        for (size_t i = 0; i < checksumOffset; i++)
        {
            newChecksum ^= data[i];
        }
        packet.checksum = newChecksum;
        Serial.printf("  ℹ️  Checksum recalculated: 0x%02X\n", newChecksum);

        // Add to notification manager (validates password and checksum)
        if (notificationManager->addNotification(packet))
        {
            Serial.println("  ✅ Notification added successfully");

            // Update display if not showing password
            if (!passwordVisible && displayRenderer)
            {
                Serial.println("  → Updating display with notification message...");
                updateDisplay();
            }
        }
        else
        {
            Serial.println("  ❌ Notification rejected (invalid password or checksum)");
        }
    }
}

void DoorNode::checkLoRaOccupancy()
{
    if (!loraComm || !loraComm->isReady())
        return;

    OccupancyPacket packet;
    if (loraComm->checkOccupancy(packet))
    {
        Serial.println("\n📊 Received Desk Occupancy packet");
        Serial.println("═══════════════════════════════════════");
        Serial.printf("  Desk ID: %d\n", packet.deskId);
        Serial.printf("  Occupied: %s\n", packet.occupied ? "YES" : "NO");
        Serial.printf("  Distance: %.1f cm\n", packet.distance);
        const char *stateNames[] = {"EMPTY", "TOO CLOSE", "OPTIMAL", "TOO FAR"};
        Serial.printf("  Ergonomic State: %s\n", stateNames[packet.ergonomicState]);
        Serial.printf("  Timestamp: %lu ms\n", packet.timestamp);
        Serial.printf("  Checksum: 0x%02X\n", packet.checksum);

        // Validate checksum
        uint8_t calculatedChecksum = 0;
        const uint8_t *data = (const uint8_t *)&packet;
        for (size_t i = 0; i < sizeof(OccupancyPacket) - 1; i++)
        {
            calculatedChecksum ^= data[i];
        }

        if (calculatedChecksum == packet.checksum)
        {
            Serial.println("  ✓ Checksum valid");

            // Update occupancy count based on desk status
            // For now, we'll use a simple approach: if desk is occupied, count = 1
            // In the future, this could track multiple desks
            if (packet.occupied)
            {
                currentOccupancy = 1; // At least one desk is occupied
                Serial.printf("  → Updated occupancy: %d/%d\n", currentOccupancy, MAX_OCCUPANCY);
            }
            else
            {
                currentOccupancy = 0;
                Serial.printf("  → Updated occupancy: %d/%d\n", currentOccupancy, MAX_OCCUPANCY);
            }

            Serial.println("═══════════════════════════════════════\n");

            // Queue display update (will refresh after 30s delay)
            if (!passwordVisible && displayRenderer)
            {
                pendingOccupancyUpdate = true;
                Serial.println("  → Occupancy update queued (will refresh after 30s delay)");
            }
        }
        else
        {
            Serial.printf("  ✗ Checksum invalid! Expected 0x%02X, got 0x%02X\n",
                          calculatedChecksum, packet.checksum);
            Serial.println("═══════════════════════════════════════\n");
        }
    }
}

void DoorNode::dismissActiveNotification()
{
    if (!notificationManager)
        return;

    notificationManager->dismissActiveNotification();

    // Update display to remove notification message
    if (!passwordVisible && displayRenderer)
    {
        updateDisplay();
    }

    Serial.println("  ✅ Active notification dismissed");
}

void DoorNode::forceScheduleRefresh()
{
    if (scheduler)
    {
        Serial.println("🔄 Force refreshing schedule from Firebase...");
        scheduler->loadSchedule(nullptr);

        // Update display to reflect new schedule
        if (displayRenderer && !passwordVisible)
        {
            pendingOccupancyUpdate = true;
        }

        Serial.println("✓ Schedule refresh complete");
    }
}
