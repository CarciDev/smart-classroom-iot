/**
 * WeatherStation.h
 *
 * TTGO LoRa32 v1.6.1 Weather Station Module
 * Environmental monitoring system with eInk display, sensors, and LoRa communication
 *
 * HARDWARE PINOUT CONNECTIONS:
 * =============================
 *
 * E-INK DISPLAY (2.7" Tri-Color EK79686) - SOFTWARE SPI:
 *   MOSI  -> GPIO 13  (Data Out)
 *   SCK   -> GPIO 4   (Clock)
 *   DC    -> GPIO 14  (Data/Command)
 *   CS    -> GPIO 15  (Chip Select)
 *   RST   -> GPIO 12  (Reset)
 *   BUSY  -> GPIO 35  (Input-only, Busy Signal)
 *   VCC   -> 3.3V
 *   GND   -> GND
 *
 * DHT11 SENSOR (Temperature/Humidity):
 *   DATA  -> GPIO 22  (Digital I/O)
 *   VCC   -> 3.3V
 *   GND   -> GND
 *   NOTE: Add 4.7kΩ pullup resistor between DATA and VCC
 *
 * PIR MOTION SENSOR (HC-SR501):
 *   OUT   -> GPIO 25  (Digital Input, Interrupt capable)
 *   VCC   -> 5V (or 3.3V if module supports it)
 *   GND   -> GND
 *
 * SOUND SENSOR (KY-038 Microphone Module):
 *   + (VCC) -> 5V or 3.3V  (5V recommended for better range)
 *   G (GND) -> GND
 *   AO (Analog Out) -> GPIO 36  (ADC1_CH0, Input-only)
 *   DO (Digital Out) -> Not connected (not used)
 *   NOTE: Adjust sensitivity potentiometer on KY-038 as needed
 *
 * BUTTON 1 (GOOD RATING):
 *   One side -> GPIO 34  (Input-only, ADC1_CH6)
 *   Other side -> GND
 *   NOTE: Add 10kΩ pullup resistor between GPIO 34 and 3.3V
 *
 * BUTTON 2 (BAD RATING):
 *   One side -> GPIO 39  (Input-only, ADC1_CH3)
 *   Other side -> GND
 *   NOTE: Add 10kΩ pullup resistor between GPIO 39 and 3.3V
 *
 * BUZZER (PWM):
 *   Positive -> GPIO 2  (via 100Ω resistor)
 *   Negative -> GND
 *
 * RELAY MODULE (Fan Control):
 *   IN    -> GPIO 0  (BOOT button pin, safe after boot)
 *   VCC   -> 5V (check relay module requirements)
 *   GND   -> GND
 *   COM   -> Fan positive wire
 *   NO    -> Power supply positive
 *   NOTE: Ensure GPIO 0 is HIGH during boot (don't hold BOOT button)
 *
 * LORA RADIO (Built-in SX1276/1278):
 *   The LoRa radio is pre-soldered and internally wired on the TTGO board.
 *   Pins below are used by RadioLib but are INTERNAL to the module.
 *   You only need to connect the antenna - no GPIO wiring required!
 *   Note: Some of these GPIOs may not be exposed on the pin headers.
 */

#ifndef WEATHER_STATION_H
#define WEATHER_STATION_H

#include <Arduino.h>
#include <DHT.h>
#include <RadioLib.h>
#include "Adafruit_ThinkInk.h"

// ===== PIN DEFINITIONS =====

// E-Ink Display (Software SPI)
#define EPD_MOSI 13
#define EPD_SCK 4
#define EPD_DC 14
#define EPD_CS 15
#define EPD_RESET 12
#define EPD_BUSY 35
#define SRAM_CS -1

// Sensors
#define DHT_PIN 22   // DHT11 temperature/humidity sensor
#define PIR_PIN 25   // HC-SR501 PIR motion sensor
#define SOUND_PIN 36 // Analog sound sensor (ADC1_CH0)

// User Interface
#define BUTTON_GOOD 34 // Good rating button (input-only, needs external pullup)
#define BUTTON_BAD 39  // Bad rating button (input-only, needs external pullup)
#define BUZZER_PIN 2   // Buzzer for feedback

// Actuators
#define RELAY_PIN 0 // Relay for fan control (BOOT button pin)

// LoRa Radio (Built-in - pins are internal to module)
// NOTE: These pin definitions are for RadioLib initialization
// The actual LoRa module is pre-wired internally on TTGO board
// Some of these GPIO numbers may not be accessible on your pin headers
#define LORA_CS 18
// #define LORA_RST 23  // Using board's LORA_RST (GPIO 14) from pins_arduino.h
#define LORA_DIO0 26
#define LORA_DIO1 33 // May not be accessible
#define LORA_DIO2 32 // May not be accessible

// ===== CONFIGURATION =====

#define DHT_TYPE DHT11
#define SOUND_SAMPLE_WINDOW 50        // Sound amplitude sample window (ms)
#define SENSOR_READ_INTERVAL 5000     // Read sensors every 5 seconds
#define DISPLAY_UPDATE_INTERVAL 60000 // Update display every 60 seconds (1 minute)
#define LORA_TRANSMIT_INTERVAL 60000  // Transmit via LoRa every 60 seconds
#define COMFORT_CALC_INTERVAL 60000   // Calculate comfort score every minute
#define MOTION_WINDOW_MS 900000       // 15-minute motion tracking window
#define ROOM_EMPTY_TIMEOUT 1800000    // 30 minutes no motion = empty room
#define BUZZER_CHIRP_DURATION 200     // Buzzer chirp duration in ms

// Comfort Score Thresholds
#define TEMP_OPTIMAL_MIN 20.0
#define TEMP_OPTIMAL_MAX 23.0
#define HUMIDITY_OPTIMAL_MIN 40.0
#define HUMIDITY_OPTIMAL_MAX 60.0
#define NOISE_THRESHOLD_GOOD 100       // Amplitude above baseline
#define NOISE_THRESHOLD_ACCEPTABLE 300 // Amplitude above baseline

// Fan Control
#define FAN_ON_TEMP 24.0
#define FAN_OFF_TEMP 22.0
#define RELAY_ACTIVE_HIGH true // Set to false if relay is active-low

// LoRa Configuration
#define LORA_FREQUENCY 915.0 // MHz (use 868.0 for EU, 915.0 for US)
#define LORA_BANDWIDTH 125.0
#define LORA_SPREADING_FACTOR 9
#define LORA_CODING_RATE 7
#define LORA_SYNC_WORD 0x12
#define LORA_TX_POWER 17 // dBm

// ===== DATA STRUCTURES =====

// LoRa packet structure
struct WeatherPacket
{
    uint8_t nodeId;       // 1 = Weather Station, 2 = Door Node
    uint8_t packetType;   // 0=Status, 1=Alert, 2=Rating
    float temperature;    // °C
    float humidity;       // %
    uint16_t noiseLevel;  // Raw ADC value (0-4095)
    uint8_t motionCount;  // Motion events in last 15 min
    uint8_t comfortScore; // 0-100
    bool fanStatus;       // Fan ON/OFF
    uint32_t timestamp;   // millis()
    uint8_t checksum;     // XOR checksum
} __attribute__((packed));

// Rating event structure
struct RatingEvent
{
    unsigned long timestamp;
    bool isGood; // true = good, false = bad
};

// ===== WEATHER STATION CLASS =====

class WeatherStation
{
public:
    WeatherStation();
    ~WeatherStation();

    // Initialization
    bool begin();
    void setupInterrupts();

    // Main loop functions
    void update();

    // Sensor reading
    void readSensors();
    float getTemperature() const { return temperature; }
    float getHumidity() const { return humidity; }
    uint16_t getNoiseLevel() const { return noiseLevel; }
    uint8_t getMotionCount() const { return motionCount; }

    // Comfort score
    void calculateComfortScore();
    uint8_t getComfortScore() const { return comfortScore; }

    // Display
    void updateDisplay();

    // Fan control
    void updateFanControl();
    bool isFanOn() const { return fanOn; }

    // LoRa communication
    bool sendLoRaPacket();

    // Button handling
    void checkButtons();
    void recordRating(bool isGood);

    // Buzzer feedback
    void chirpBuzzer();

    // Interrupt handlers (must be public for attachInterrupt)
    static void IRAM_ATTR motionISR();
    static void IRAM_ATTR button1ISR();
    static void IRAM_ATTR button2ISR();

private:
    // Hardware objects
    DHT *dht;
    ThinkInk_270_Tricolor_Z70 *display;
    SX1276 *radio;

    // Sensor data
    float temperature;
    float humidity;
    uint16_t noiseLevel;
    uint8_t motionCount;

    // Aggregation arrays for averaging over 30 seconds
    static const int MAX_SAMPLES = 6; // 6 samples over 30 seconds (every 5 sec)
    float tempSamples[6];
    float humiditySamples[6];
    uint16_t noiseSamples[6];
    int sampleIndex;
    int sampleCount;

    // Motion tracking
    static volatile uint8_t motionEventCount;
    static volatile unsigned long lastMotionTime;
    unsigned long motionWindowStart;

    // Button tracking
    static volatile bool button1Pressed;
    static volatile bool button2Pressed;
    static volatile unsigned long lastButton1Press;
    static volatile unsigned long lastButton2Press;

    // Comfort score components
    uint8_t comfortScore;
    float tempScore;
    float humidityScore;
    float noiseScore;
    float activityScore;

    // Fan control
    bool fanOn;

    // Timing variables
    unsigned long lastSensorRead;
    unsigned long lastDisplayUpdate;
    unsigned long lastLoRaTransmit;
    unsigned long lastComfortCalc;

    // Rating history
    static const int MAX_RATINGS = 10;
    RatingEvent ratings[MAX_RATINGS];
    int ratingIndex;

    // Helper functions
    float calculateTempScore(float temp);
    float calculateHumidityScore(float humidity);
    float calculateNoiseScore(uint16_t noiseRaw);
    float calculateActivityScore(uint8_t motionEvents);

    void setFanState(bool on);
    bool shouldFanBeOn();

    void drawDisplayLayout();
    void updateAverages(); // Calculate averages from samples

    uint8_t calculateChecksum(const WeatherPacket &packet);
};

#endif // WEATHER_STATION_H
