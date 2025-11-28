/**
 * DeskNode.cpp
 *
 * Implementation of TTGO LoRa32 Desk Occupancy & Ergonomic Monitor
 */

#include "DeskNode.h"

// ===== CONSTRUCTOR & DESTRUCTOR =====

DeskNode::DeskNode()
{
    // Create Module for LoRa
    Module *loraModule = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);
    radio = new SX1276(loraModule);

    // Initialize sensor data
    currentDistance = 0.0;
    averageDistance = 0.0;
    sampleIndex = 0;
    sampleCount = 0;
    for (int i = 0; i < OCCUPANCY_SAMPLES; i++)
    {
        distanceSamples[i] = 0.0;
    }

    // Initialize state
    occupied = false;
    previousOccupied = false;
    currentCategory = DIST_EMPTY;
    previousCategory = DIST_EMPTY;

    // Initialize timing
    lastSensorRead = 0;
    lastLoRaTransmit = 0;
    categoryStartTime = 0;
}

DeskNode::~DeskNode()
{
    delete radio;
}

// ===== INITIALIZATION =====

bool DeskNode::begin()
{
    Serial.println("\n=== Desk Node Initialization ===");

    // Initialize GPIO pins
    Serial.println("Configuring GPIO pins...");

    // HC-SR04 Ultrasonic sensor
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);
    Serial.printf("  HC-SR04 TRIG: GPIO %d (OUTPUT)\n", TRIG_PIN);
    Serial.printf("  HC-SR04 ECHO: GPIO %d (INPUT)\n", ECHO_PIN);
    Serial.println();

    // LED functionality disabled
    Serial.println("LED feedback: DISABLED (sensor only mode)");

    // Initialize LoRa radio
    Serial.println("\nInitializing LoRa radio...");
    Serial.printf("  Frequency: %.1f MHz\n", LORA_FREQUENCY);
    Serial.printf("  Bandwidth: %.1f kHz\n", LORA_BANDWIDTH);
    Serial.printf("  Spreading Factor: SF%d\n", LORA_SPREADING_FACTOR);
    Serial.printf("  Coding Rate: 4/%d\n", LORA_CODING_RATE);
    Serial.printf("  Sync Word: 0x%02X\n", LORA_SYNC_WORD);
    Serial.printf("  TX Power: %d dBm\n", LORA_TX_POWER);

    int state = radio->begin(LORA_FREQUENCY, LORA_BANDWIDTH,
                             LORA_SPREADING_FACTOR, LORA_CODING_RATE,
                             LORA_SYNC_WORD, LORA_TX_POWER);

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("  LoRa initialized successfully");

        // Start receive mode (keeps radio ready for next transmission)
        state = radio->startReceive();
        if (state != RADIOLIB_ERR_NONE)
        {
            Serial.printf("  Warning: Failed to start receive mode: %d\n", state);
        }
    }
    else
    {
        Serial.printf("  LoRa initialization failed, code: %d\n", state);
        return false;
    }

    // Initial sensor reading
    Serial.println("\nPerforming initial distance measurement...");
    currentDistance = readDistance();
    Serial.printf("  Initial distance: %.1f cm\n", currentDistance);

    // Send initial LoRa packet
    Serial.println("\nSending initial occupancy packet...");
    sendOccupancyPacket();

    Serial.println("\n=== Initialization Complete ===\n");
    Serial.println("Desk Node is now monitoring occupancy and ergonomics");
    Serial.println("Distance thresholds:");
    Serial.printf("  Empty: > %d cm\n", DISTANCE_OCCUPIED_MAX);
    Serial.printf("  Too Close (Red): < %d cm\n", DISTANCE_TOO_CLOSE);
    Serial.printf("  Optimal (Green): %d - %d cm\n", DISTANCE_OPTIMAL_MIN, DISTANCE_OPTIMAL_MAX);
    Serial.printf("  Too Far (Blue): > %d cm\n", DISTANCE_TOO_FAR);
    Serial.println();

    return true;
}

// ===== MAIN UPDATE LOOP =====

void DeskNode::update()
{
    unsigned long now = millis();

    // Read sensor periodically
    if (now - lastSensorRead >= SENSOR_READ_INTERVAL)
    {
        currentDistance = readDistance();
        lastSensorRead = now;

        // Update occupancy state and category
        previousOccupied = occupied;
        previousCategory = currentCategory;

        occupied = (averageDistance < DISTANCE_OCCUPIED_MAX && averageDistance > 0);
        currentCategory = categorizeDistance(averageDistance);

        // Track when category changed
        if (currentCategory != previousCategory)
        {
            categoryStartTime = now;
        }

        // Log state changes
        if (occupied != previousOccupied)
        {
            Serial.printf("\n>>> Occupancy changed: %s -> %s\n",
                         previousOccupied ? "OCCUPIED" : "EMPTY",
                         occupied ? "OCCUPIED" : "EMPTY");
        }

        if (currentCategory != previousCategory && occupied)
        {
            const char* categoryNames[] = {"EMPTY", "TOO CLOSE", "OPTIMAL", "TOO FAR"};
            Serial.printf(">>> Ergonomic state: %s (%.1f cm)\n",
                         categoryNames[currentCategory], averageDistance);
        }
    }

    // Transmit via LoRa periodically
    if (now - lastLoRaTransmit >= LORA_TRANSMIT_INTERVAL)
    {
        sendOccupancyPacket();
        lastLoRaTransmit = now;
    }

    // Small delay to prevent watchdog issues
    delay(10);
}

// ===== SENSOR READING =====

float DeskNode::measureDistance()
{
    // Ensure trigger is low
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    // Send 10μs pulse to trigger
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Measure echo pulse duration
    long duration = pulseIn(ECHO_PIN, HIGH, TIMEOUT_US);

    // Calculate distance in cm
    if (duration == 0)
    {
        // Timeout - no echo received
        return MAX_DISTANCE;
    }

    float distance = duration * SOUND_SPEED / 2.0;

    // Validate range
    if (distance < 2.0 || distance > MAX_DISTANCE)
    {
        return MAX_DISTANCE;
    }

    return distance;
}

float DeskNode::readDistance()
{
    // Take measurement
    float distance = measureDistance();

    // Store sample in circular buffer
    distanceSamples[sampleIndex] = distance;
    sampleIndex = (sampleIndex + 1) % OCCUPANCY_SAMPLES;
    if (sampleCount < OCCUPANCY_SAMPLES)
    {
        sampleCount++;
    }

    // Update average
    updateAverages();

    Serial.printf("Distance: %.1f cm (Avg: %.1f cm over %d samples)\n",
                  distance, averageDistance, sampleCount);

    return distance;
}

void DeskNode::updateAverages()
{
    // Calculate average from all collected samples
    float sum = 0;
    for (int i = 0; i < sampleCount; i++)
    {
        sum += distanceSamples[i];
    }
    averageDistance = sum / sampleCount;
}

// ===== DISTANCE CATEGORIZATION =====

DistanceCategory DeskNode::categorizeDistance(float distance)
{
    if (distance >= DISTANCE_OCCUPIED_MAX)
    {
        return DIST_EMPTY;
    }
    else if (distance < DISTANCE_TOO_CLOSE)
    {
        return DIST_TOO_CLOSE;
    }
    else if (distance >= DISTANCE_OPTIMAL_MIN && distance <= DISTANCE_OPTIMAL_MAX)
    {
        return DIST_OPTIMAL;
    }
    else // distance > DISTANCE_TOO_FAR
    {
        return DIST_TOO_FAR;
    }
}

// ===== LED CONTROL (DISABLED) =====
// LED functionality has been disabled to simplify the desk node
// Uncomment and rebuild with FastLED library to re-enable

// ===== LORA COMMUNICATION =====

uint8_t DeskNode::calculateChecksum(const OccupancyPacket &packet)
{
    const uint8_t *data = (const uint8_t *)&packet;
    uint8_t checksum = 0;
    for (size_t i = 0; i < sizeof(OccupancyPacket) - 1; i++)
    {
        checksum ^= data[i];
    }
    return checksum;
}

bool DeskNode::sendOccupancyPacket()
{
    OccupancyPacket packet = {};
    packet.packetType = PKT_TYPE_OCCUPANCY;
    packet.deskId = DESK_ID;
    packet.occupied = occupied ? 1 : 0;
    packet.distance = averageDistance;
    packet.ergonomicState = (uint8_t)currentCategory;
    packet.timestamp = millis();
    packet.checksum = 0;
    packet.checksum = calculateChecksum(packet);

    Serial.println("\n--- Transmitting Occupancy Packet ---");
    Serial.printf("  Desk ID: %d\n", packet.deskId);
    Serial.printf("  Occupied: %s\n", packet.occupied ? "YES" : "NO");
    Serial.printf("  Distance: %.1f cm\n", packet.distance);
    const char* stateNames[] = {"EMPTY", "TOO CLOSE", "OPTIMAL", "TOO FAR"};
    Serial.printf("  Ergonomic State: %s\n", stateNames[packet.ergonomicState]);
    Serial.printf("  Timestamp: %lu ms\n", packet.timestamp);
    Serial.printf("  Checksum: 0x%02X\n", packet.checksum);
    Serial.printf("  Packet Size: %d bytes\n", sizeof(OccupancyPacket));

    // Print packet as hex
    const uint8_t *data = (const uint8_t *)&packet;
    Serial.print("  Hex: ");
    for (size_t i = 0; i < sizeof(OccupancyPacket); i++)
    {
        Serial.printf("%02X ", data[i]);
    }
    Serial.println();

    int state = radio->transmit((uint8_t *)&packet, sizeof(OccupancyPacket));

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("  ✅ LoRa transmission successful");
        radio->startReceive();
        return true;
    }
    else
    {
        Serial.printf("  ❌ LoRa transmission failed, code: %d\n", state);
        radio->startReceive();
        return false;
    }
}
