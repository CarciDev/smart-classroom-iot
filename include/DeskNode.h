/**
 * DeskNode.h
 *
 * TTGO LoRa32 v1.6.1 Desk Occupancy & Ergonomic Monitor
 * Ultrasonic sensor-based desk occupancy detection with ergonomic feedback
 *
 * HARDWARE PINOUT CONNECTIONS:
 * =============================
 *
 * HC-SR04 ULTRASONIC SENSOR:
 *   TRIG  -> GPIO 25  (Output - Trigger pulse)
 *   ECHO  -> GPIO 36  (Input-only - Echo reception, ADC1_CH0)
 *   VCC   -> 5V       (Power supply)
 *   GND   -> GND      (Ground)
 *
 * LED FEEDBACK: DISABLED
 *   (LED functionality removed for simplicity)
 *
 * LORA RADIO (Built-in SX1276/1278):
 *   The LoRa radio is pre-soldered and internally wired on the TTGO board.
 *   Pins below are used by RadioLib but are INTERNAL to the module.
 *   You only need to connect the antenna - no GPIO wiring required!
 */

#ifndef DESK_NODE_H
#define DESK_NODE_H

#include <Arduino.h>
#include <RadioLib.h>
#include "CommonTypes.h"

// Disable LED functionality for now
// #define ENABLE_LED

// ===== PIN DEFINITIONS =====

// HC-SR04 Ultrasonic Sensor
#define TRIG_PIN 25  // Trigger pin (output)
#define ECHO_PIN 36  // Echo pin (input-only, perfect for echo reading)

// LoRa Radio (Built-in - pins are internal to module)
#define LORA_CS 18
#define LORA_RST 23
#define LORA_DIO0 26
#define LORA_DIO1 33

// ===== CONFIGURATION =====

// Distance Thresholds (in cm)
#define DISTANCE_TOO_CLOSE 40      // Red LED: < 40cm
#define DISTANCE_OPTIMAL_MIN 40    // Green LED: 40-70cm
#define DISTANCE_OPTIMAL_MAX 70
#define DISTANCE_TOO_FAR 70        // Blue LED: > 70cm
#define DISTANCE_OCCUPIED_MAX 120  // Consider desk occupied if < 120cm

// Timing Configuration
#define SENSOR_READ_INTERVAL 500      // Read ultrasonic sensor every 500ms
#define LORA_TRANSMIT_INTERVAL 10000  // Transmit occupancy every 10 seconds
#define FLASH_WARNING_THRESHOLD 30000 // Flash LED if bad posture > 30 seconds
#define LED_FLASH_INTERVAL 250        // LED flash rate (250ms on/off)

// LoRa Configuration (must match Door Node)
#define LORA_FREQUENCY 915.0
#define LORA_BANDWIDTH 125.0
#define LORA_SPREADING_FACTOR 9
#define LORA_CODING_RATE 7
#define LORA_SYNC_WORD 0x12
#define LORA_TX_POWER 17

// Ultrasonic Sensor Configuration
#define SOUND_SPEED 0.034         // Speed of sound in cm/μs
#define MAX_DISTANCE 400          // Maximum measurable distance (cm)
#define TIMEOUT_US 24000          // Timeout for echo (400cm / 0.034 * 2)

// Occupancy Detection
#define OCCUPANCY_SAMPLES 5       // Number of samples to average
#define DESK_ID 1                 // Unique desk identifier (change for each desk)

// ===== DATA STRUCTURES =====

// Distance Categories for LED Control
enum DistanceCategory
{
    DIST_EMPTY,        // No one at desk (> 120cm)
    DIST_TOO_CLOSE,    // Too close (< 40cm) - Red LED
    DIST_OPTIMAL,      // Optimal (40-70cm) - Green LED
    DIST_TOO_FAR       // Too far (> 70cm) - Blue LED
};

// ===== DESK NODE CLASS =====

class DeskNode
{
public:
    DeskNode();
    ~DeskNode();

    // Initialization
    bool begin();

    // Main loop functions
    void update();

    // Sensor reading
    float readDistance();
    DistanceCategory getDistanceCategory() const { return currentCategory; }
    bool isOccupied() const { return occupied; }
    float getAverageDistance() const { return averageDistance; }

    // LED Control (disabled)
    // void updateLEDs();
    // void setLED(DistanceCategory category, bool flashing);

    // LoRa Communication
    bool sendOccupancyPacket();

private:
    // Hardware objects
    SX1276 *radio;

    // Sensor data
    float currentDistance;
    float averageDistance;
    float distanceSamples[OCCUPANCY_SAMPLES];
    int sampleIndex;
    int sampleCount;

    // Occupancy state
    bool occupied;
    bool previousOccupied;
    DistanceCategory currentCategory;
    DistanceCategory previousCategory;

    // Timing tracking
    unsigned long lastSensorRead;
    unsigned long lastLoRaTransmit;
    unsigned long categoryStartTime;    // When current category started

    // Helper functions
    float measureDistance();
    void updateAverages();
    DistanceCategory categorizeDistance(float distance);
    void checkPostureWarning();
    uint8_t calculateChecksum(const OccupancyPacket &packet);
};

#endif // DESK_NODE_H
