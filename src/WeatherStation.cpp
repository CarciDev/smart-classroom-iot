/**
 * WeatherStation.cpp
 *
 * Implementation of TTGO LoRa32 Weather Station
 */

#include "WeatherStation.h"

// Static member initialization
volatile uint8_t WeatherStation::motionEventCount = 0;
volatile unsigned long WeatherStation::lastMotionTime = 0;
volatile bool WeatherStation::button1Pressed = false;
volatile bool WeatherStation::button2Pressed = false;
volatile unsigned long WeatherStation::lastButton1Press = 0;
volatile unsigned long WeatherStation::lastButton2Press = 0;

// Singleton instance for ISR access
static WeatherStation *instancePtr = nullptr;

// ===== INTERRUPT SERVICE ROUTINES =====

void IRAM_ATTR WeatherStation::motionISR()
{
    unsigned long now = millis();
    lastMotionTime = now;
    motionEventCount++;
}

void IRAM_ATTR WeatherStation::button1ISR()
{
    unsigned long now = millis();
    if (now - lastButton1Press > 200)
    { // 200ms debounce
        button1Pressed = true;
        lastButton1Press = now;
    }
}

void IRAM_ATTR WeatherStation::button2ISR()
{
    unsigned long now = millis();
    if (now - lastButton2Press > 200)
    { // 200ms debounce
        button2Pressed = true;
        lastButton2Press = now;
    }
}

// ===== CONSTRUCTOR & DESTRUCTOR =====

WeatherStation::WeatherStation()
{
    // Initialize hardware objects
    dht = new DHT(DHT_PIN, DHT_TYPE);
    display = new ThinkInk_270_Tricolor_Z70(EPD_MOSI, EPD_SCK, EPD_DC,
                                            EPD_RESET, EPD_CS, SRAM_CS, EPD_BUSY);
    // Create Module for LoRa (using board's LORA_RST from pins_arduino.h)
    Module *loraModule = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);
    radio = new SX1276(loraModule);

    // Initialize sensor data
    temperature = 0.0;
    humidity = 0.0;
    noiseLevel = 0;
    motionCount = 0;

    // Initialize aggregation arrays
    sampleIndex = 0;
    sampleCount = 0;
    for (int i = 0; i < MAX_SAMPLES; i++)
    {
        tempSamples[i] = 0.0;
        humiditySamples[i] = 0.0;
        noiseSamples[i] = 0;
    }

    // Initialize scores
    comfortScore = 0;
    tempScore = 0;
    humidityScore = 0;
    noiseScore = 0;
    activityScore = 0;

    // Initialize state
    fanOn = false;
    motionWindowStart = 0;
    ratingIndex = 0;

    // Initialize timing
    lastSensorRead = 0;
    lastDisplayUpdate = 0;
    lastLoRaTransmit = 0;
    lastComfortCalc = 0;

    // Set instance pointer for ISR access
    instancePtr = this;
}

WeatherStation::~WeatherStation()
{
    delete dht;
    delete display;
    delete radio;
}

// ===== INITIALIZATION =====

bool WeatherStation::begin()
{
    Serial.println("\n=== Weather Station Initialization ===");

    // Initialize pin modes
    Serial.println("Configuring GPIO pins...");

    // Relay (output)
    pinMode(RELAY_PIN, OUTPUT);
    setFanState(false); // Start with fan off

    // Buzzer (output)
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    // PIR sensor (input with interrupt)
    pinMode(PIR_PIN, INPUT);

    // Buttons (input-only pins, external pullups required)
    pinMode(BUTTON_GOOD, INPUT);
    pinMode(BUTTON_BAD, INPUT);

    // Sound sensor (analog input - no pinMode needed for ADC pins)

    Serial.println("  Button BAD Pin (GPIO 39): INPUT");
    Serial.println("  PIR Pin (GPIO 25): INPUT");
    Serial.println();

    // Initialize DHT sensor
    Serial.println("\nInitializing DHT11 sensor...");
    dht->begin();
    delay(2000); // DHT11 needs time to stabilize
    Serial.println("  DHT11 ready");

    // Initialize E-Ink display
    Serial.println("\nInitializing E-Ink display...");
    display->begin(THINKINK_TRICOLOR);
    Serial.println("  E-Ink display ready (264x176 tri-color)");

    // Initial display clear
    Serial.println("  Clearing display buffer...");
    display->clearBuffer();
    display->setTextColor(EPD_BLACK);
    display->setTextSize(2);
    display->setCursor(20, 70);
    display->print("Initializing...");
    Serial.println("  Updating display (this takes ~15 seconds)...");
    display->display();
    Serial.println("  Display updated");

    // Initialize LoRa radio
    int state = radio->begin(LORA_FREQUENCY, LORA_BANDWIDTH,
                             LORA_SPREADING_FACTOR, LORA_CODING_RATE,
                             LORA_SYNC_WORD, LORA_TX_POWER);

    if (state == RADIOLIB_ERR_NONE)
    {
        // Start receive mode (keeps radio ready for next transmission)
        state = radio->startReceive();
        if (state != RADIOLIB_ERR_NONE)
        {
            Serial.printf("✗ LoRa: Failed to start receive mode: %d\n", state);
        }
    }
    else
    {
        Serial.printf("✗ LoRa initialization failed, code: %d\n", state);
    }

    // Setup interrupts
    setupInterrupts();

    // Initial sensor read
    Serial.println("\nPerforming initial sensor read...");
    readSensors();

    // Calculate initial comfort score
    Serial.println("Calculating initial comfort score...");
    calculateComfortScore();

    // Send initial LoRa packet for immediate sync with DoorNode
    sendLoRaPacket();

    Serial.println("\n=== Initialization Complete ===\n");
    chirpBuzzer(); // Signal ready

    return true;
}

void WeatherStation::setupInterrupts()
{
    Serial.println("\nAttaching interrupts...");

    // PIR motion sensor interrupt
    attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionISR, RISING);
    Serial.println("  PIR interrupt attached (GPIO 25, RISING)");

    // Button interrupts disabled for now
    // attachInterrupt(digitalPinToInterrupt(BUTTON_GOOD), button1ISR, FALLING);
    // attachInterrupt(digitalPinToInterrupt(BUTTON_BAD), button2ISR, FALLING);
    Serial.println("  Button interrupts disabled");
}

// ===== MAIN UPDATE LOOP =====

void WeatherStation::update()
{
    unsigned long now = millis();

    // Read sensors periodically
    if (now - lastSensorRead >= SENSOR_READ_INTERVAL)
    {
        readSensors();
        lastSensorRead = now;
    }

    // Calculate comfort score periodically
    if (now - lastComfortCalc >= COMFORT_CALC_INTERVAL)
    {
        calculateComfortScore();
        updateFanControl();
        lastComfortCalc = now;
    }

    // Update display periodically (slow operation - 15 seconds)
    if (now - lastDisplayUpdate >= DISPLAY_UPDATE_INTERVAL)
    {
        updateDisplay();
        lastDisplayUpdate = now;
    }

    // No longer needed - Door Node accepts STATUS packets directly without handshake
    // checkLoRaHandshake();

    // Transmit via LoRa periodically
    if (now - lastLoRaTransmit >= LORA_TRANSMIT_INTERVAL)
    {
        sendLoRaPacket();
        lastLoRaTransmit = now;
    }

    // Button presses disabled for now
    // checkButtons();

    // Small delay to prevent watchdog issues
    delay(10);
}

// ===== SENSOR READING =====

void WeatherStation::readSensors()
{
    // Read DHT11
    float newTemp = dht->readTemperature();
    float newHumidity = dht->readHumidity();

    // Read sound sensor (analog) - amplitude-based detection
    unsigned long startMillis = millis();
    int signalMax = 0;
    int signalMin = 4095;

    while (millis() - startMillis < SOUND_SAMPLE_WINDOW)
    {
        int sample = analogRead(SOUND_PIN);
        if (sample > signalMax)
            signalMax = sample;
        if (sample < signalMin)
            signalMin = sample;
    }

    uint16_t newNoise = signalMax - signalMin; // Peak-to-peak amplitude

    // Store samples in circular buffer
    if (!isnan(newTemp) && !isnan(newHumidity))
    {
        tempSamples[sampleIndex] = newTemp;
        humiditySamples[sampleIndex] = newHumidity;
        noiseSamples[sampleIndex] = newNoise;

        sampleIndex = (sampleIndex + 1) % MAX_SAMPLES;
        if (sampleCount < MAX_SAMPLES)
        {
            sampleCount++;
        }

        // Calculate averages from all samples
        updateAverages();

        Serial.printf("Sample %d/%d - Temp: %.1f°C, Humidity: %.1f%%, Noise: %d\n",
                      sampleCount, MAX_SAMPLES, newTemp, newHumidity, newNoise);
    }
    else
    {
        Serial.println("Warning: DHT11 read failed, skipping sample");
    }

    // Update motion count from interrupt counter
    motionCount = motionEventCount;

    // Reset motion counter every 15 minutes
    unsigned long now = millis();
    if (now - motionWindowStart >= MOTION_WINDOW_MS)
    {
        motionEventCount = 0;
        motionWindowStart = now;
    }

    // Debug output with averaged values
    Serial.printf("Averaged - Temp: %.1f°C, Humidity: %.1f%%, Noise: %d, Motion: %d/15min\n",
                  temperature, humidity, noiseLevel, motionCount);
}

void WeatherStation::updateAverages()
{
    // Calculate averages from all collected samples
    float tempSum = 0;
    float humiditySum = 0;
    uint32_t noiseSum = 0;

    for (int i = 0; i < sampleCount; i++)
    {
        tempSum += tempSamples[i];
        humiditySum += humiditySamples[i];
        noiseSum += noiseSamples[i];
    }

    temperature = tempSum / sampleCount;
    humidity = humiditySum / sampleCount;
    noiseLevel = noiseSum / sampleCount;
}

// ===== COMFORT SCORE CALCULATION =====

float WeatherStation::calculateTempScore(float temp)
{
    if (temp >= TEMP_OPTIMAL_MIN && temp <= TEMP_OPTIMAL_MAX)
        return 100;
    if (temp >= 18 && temp < TEMP_OPTIMAL_MIN)
        return 100 - (TEMP_OPTIMAL_MIN - temp) * 20;
    if (temp > TEMP_OPTIMAL_MAX && temp <= 26)
        return 100 - (temp - TEMP_OPTIMAL_MAX) * 20;
    if (temp >= 16 && temp < 18)
        return 60 - (18 - temp) * 15;
    if (temp > 26 && temp <= 28)
        return 60 - (temp - 26) * 15;
    return max(0.0f, 30 - abs(temp - 22) * 5);
}

float WeatherStation::calculateHumidityScore(float hum)
{
    if (hum >= HUMIDITY_OPTIMAL_MIN && hum <= HUMIDITY_OPTIMAL_MAX)
        return 100;
    if (hum >= 30 && hum < HUMIDITY_OPTIMAL_MIN)
        return 100 - (HUMIDITY_OPTIMAL_MIN - hum) * 5;
    if (hum > HUMIDITY_OPTIMAL_MAX && hum <= 70)
        return 100 - (hum - HUMIDITY_OPTIMAL_MAX) * 5;
    if (hum < 30)
        return max(0.0f, 50 - (30 - hum) * 2);
    if (hum > 70)
        return max(0.0f, 50 - (hum - 70) * 2);
    return 0;
}

float WeatherStation::calculateNoiseScore(uint16_t noiseRaw)
{
    // Map ADC reading (0-4095) to approximate dB (30-100)
    float approxDb = map(noiseRaw, 0, 4095, 30, 100);

    if (approxDb < NOISE_THRESHOLD_GOOD)
        return 100;
    if (approxDb >= NOISE_THRESHOLD_GOOD && approxDb < NOISE_THRESHOLD_ACCEPTABLE)
    {
        return 100 - (approxDb - NOISE_THRESHOLD_GOOD) * 4;
    }
    if (approxDb >= NOISE_THRESHOLD_ACCEPTABLE && approxDb < 80)
    {
        return 40 - (approxDb - NOISE_THRESHOLD_ACCEPTABLE) * 2;
    }
    return max(0.0f, 10 - (approxDb - 80));
}

float WeatherStation::calculateActivityScore(uint8_t motionEvents)
{
    if (motionEvents >= 2 && motionEvents <= 5)
        return 100;
    if (motionEvents == 0 || motionEvents == 1)
        return 60;
    if (motionEvents > 5 && motionEvents <= 10)
        return 80;
    if (motionEvents > 10)
        return max(0.0f, 80.0f - (motionEvents - 10) * 5.0f);
    return 50;
}

void WeatherStation::calculateComfortScore()
{
    // Calculate individual sub-scores
    tempScore = calculateTempScore(temperature);
    humidityScore = calculateHumidityScore(humidity);
    noiseScore = calculateNoiseScore(noiseLevel);
    activityScore = calculateActivityScore(motionCount);

    // Weighted average (40% temp, 30% humidity, 20% noise, 10% activity)
    float score = (0.40 * tempScore) +
                  (0.30 * humidityScore) +
                  (0.20 * noiseScore) +
                  (0.10 * activityScore);

    comfortScore = (uint8_t)constrain(score, 0, 100);

    Serial.printf("Comfort Score: %d (Temp: %.0f, Hum: %.0f, Noise: %.0f, Activity: %.0f)\n",
                  comfortScore, tempScore, humidityScore, noiseScore, activityScore);
}

// ===== FAN CONTROL =====

bool WeatherStation::shouldFanBeOn()
{
    unsigned long now = millis();

    // Turn off if room empty for >30 minutes
    if ((now - lastMotionTime) > ROOM_EMPTY_TIMEOUT)
    {
        return false;
    }

    // Temperature-based control
    if (temperature > FAN_ON_TEMP)
    {
        return true; // Too hot, turn on
    }

    if (temperature < FAN_OFF_TEMP)
    {
        return false; // Too cold, turn off
    }

    // Maintain current state if in acceptable range
    if (fanOn && temperature >= 23.0)
    {
        return true;
    }

    // Comfort-based override
    if (comfortScore < 60 && temperature > 23.0)
    {
        return true;
    }

    return false;
}

void WeatherStation::setFanState(bool on)
{
    if (RELAY_ACTIVE_HIGH)
    {
        digitalWrite(RELAY_PIN, on ? HIGH : LOW);
    }
    else
    {
        digitalWrite(RELAY_PIN, on ? LOW : HIGH);
    }
    fanOn = on;
    Serial.printf("Fan: %s\n", on ? "ON" : "OFF");
}

void WeatherStation::updateFanControl()
{
    bool shouldBeOn = shouldFanBeOn();

    if (shouldBeOn != fanOn)
    {
        setFanState(shouldBeOn);
    }
}

// ===== DISPLAY UPDATE =====

void WeatherStation::updateDisplay()
{
    Serial.println("Updating display...");
    display->clearBuffer();

    // Use default font for consistent spacing
    display->setFont();
    int16_t x1, y1;
    uint16_t w, h;

    // === HEADER: Room ID ===
    // Room ID (top right)
    display->setTextSize(1);
    display->setTextColor(EPD_RED);
    display->getTextBounds("H961", 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 8, 4);
    display->print("H961");

    // === COMFORT SCORE - Large centered ===
    display->setTextSize(3);
    if (comfortScore < 40 || comfortScore > 90)
    {
        display->setTextColor(EPD_RED);
    }
    else
    {
        display->setTextColor(EPD_BLACK);
    }

    char scoreStr[4];
    sprintf(scoreStr, "%d", comfortScore);
    display->getTextBounds(scoreStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor((264 - w) / 2, 22);
    display->print(scoreStr);

    // Label below score
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    String label = "Comfort Score";
    display->getTextBounds(label.c_str(), 0, 0, &x1, &y1, &w, &h);
    display->setCursor((264 - w) / 2, 52);
    display->print(label);

    // Divider line
    display->drawLine(0, 62, 264, 62, EPD_BLACK);

    // === SENSOR DATA - 2x2 Grid with proper spacing ===
    int col1_x = 10;
    int col2_x = 137;
    int row1_y = 76;
    int row2_y = 110;
    int row3_y = 144;

    // Temperature
    display->setTextSize(2);
    if (temperature < 18 || temperature > 26)
    {
        display->setTextColor(EPD_RED);
    }
    else
    {
        display->setTextColor(EPD_BLACK);
    }
    display->setCursor(col1_x, row1_y);
    display->print(temperature, 1);
    display->setTextSize(1);
    display->setCursor(col1_x + 54, row1_y + 8);
    display->print("C");

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    display->setCursor(col1_x, row1_y + 18);
    display->print("TEMP");

    // Humidity
    display->setTextSize(2);
    if (humidity < 30 || humidity > 70)
    {
        display->setTextColor(EPD_RED);
    }
    else
    {
        display->setTextColor(EPD_BLACK);
    }
    display->setCursor(col2_x, row1_y);
    display->print(humidity, 0);
    display->setTextSize(1);
    display->setCursor(col2_x + 30, row1_y + 8);
    display->print("%");

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    display->setCursor(col2_x, row1_y + 18);
    display->print("HUMIDITY");

    // Noise
    display->setTextSize(2);
    float approxDb = map(noiseLevel, 0, 4095, 30, 100);
    if (approxDb > 80)
    {
        display->setTextColor(EPD_RED);
    }
    else
    {
        display->setTextColor(EPD_BLACK);
    }
    display->setCursor(col1_x, row2_y);
    display->print(noiseLevel);

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    display->setCursor(col1_x, row2_y + 18);
    display->print("NOISE");

    // Motion
    display->setTextSize(2);
    display->setTextColor(EPD_BLACK);
    display->setCursor(col2_x, row2_y);
    display->print(motionCount);

    display->setTextSize(1);
    display->setCursor(col2_x, row2_y + 18);
    display->print("MOTION");

    // === FOOTER: Fan Status ===
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    display->setCursor(10, row3_y);
    display->print("Fan: ");

    if (!fanOn && temperature > 24)
    {
        display->setTextColor(EPD_RED);
    }
    else
    {
        display->setTextColor(EPD_BLACK);
    }
    display->print(fanOn ? "ON" : "OFF");

    // === BUTTON INDICATORS ===
    // Draw button labels at bottom
    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);

    // Good button (left)
    display->setCursor(10, 168);
    display->print("[GOOD]");

    // Bad button (right)
    display->setCursor(210, 168);
    display->print("[BAD]");

    // Update display (takes ~16 seconds for tri-color)
    Serial.println("  Sending to display (16 seconds)...");
    display->display();
    Serial.println("  Display updated");
} // ===== LORA COMMUNICATION =====

uint8_t WeatherStation::calculateChecksum(const WeatherPacket &packet)
{
    const uint8_t *data = (const uint8_t *)&packet;
    uint8_t checksum = 0;
    for (size_t i = 0; i < sizeof(WeatherPacket) - 1; i++)
    {
        checksum ^= data[i];
    }
    return checksum;
}

void printPacketHex(const WeatherPacket &packet, const char *label)
{
    const uint8_t *data = (const uint8_t *)&packet;
    Serial.printf("%s (20 bytes): ", label);
    for (size_t i = 0; i < sizeof(WeatherPacket); i++)
    {
        Serial.printf("%02X ", data[i]);
        if (i == 9)
            Serial.print(" | "); // Visual separator at halfway
    }
    Serial.println();

    // Detailed field breakdown
    Serial.printf("  Fields: nodeId=%d, type=%d, temp=%.1f, hum=%.1f, noise=%d, motion=%d, comfort=%d, fan=%d, time=%lu, check=0x%02X\n",
                  packet.nodeId, packet.packetType, packet.temperature, packet.humidity,
                  packet.noiseLevel, packet.motionCount, packet.comfortScore,
                  packet.fanStatus, packet.timestamp, packet.checksum);
}

void WeatherStation::checkLoRaHandshake()
{
    // Handshake disabled - Weather Station only transmits STATUS packets
    // Door Node listens and accepts STATUS packets directly
    // No bidirectional communication needed
}

bool WeatherStation::sendLoRaPacket()
{
    WeatherPacket packet = {};           // Zero-initialize all fields
    packet.nodeId = 1;                   // Weather Station
    packet.packetType = PKT_TYPE_STATUS; // Regular status update
    packet.temperature = temperature;
    packet.humidity = humidity;
    packet.noiseLevel = noiseLevel;
    packet.motionCount = motionCount;
    packet.comfortScore = comfortScore;
    packet.fanStatus = fanOn;
    packet.timestamp = millis();
    packet.checksum = 0; // Initialize to 0 before calculating
    packet.checksum = calculateChecksum(packet);

    Serial.printf("Transmitting packet - Checksum: 0x%02X, Size: %d bytes\n",
                  packet.checksum, sizeof(packet));
    printPacketHex(packet, "TX STATUS");

    int state = radio->transmit((uint8_t *)&packet, sizeof(packet));

    if (state == RADIOLIB_ERR_NONE)
    {
        Serial.println("LoRa packet transmitted successfully");
        radio->startReceive();
        return true;
    }
    else
    {
        Serial.printf("LoRa transmission failed, code: %d\n", state);
        radio->startReceive();
        return false;
    }
}

// ===== BUTTON HANDLING =====

void WeatherStation::checkButtons()
{
    if (button1Pressed)
    {
        button1Pressed = false;
        Serial.println("GOOD button pressed");
        recordRating(true);
        chirpBuzzer();
    }

    if (button2Pressed)
    {
        button2Pressed = false;
        Serial.println("BAD button pressed");
        recordRating(false);
        chirpBuzzer();
    }
}

void WeatherStation::recordRating(bool isGood)
{
    ratings[ratingIndex].timestamp = millis();
    ratings[ratingIndex].isGood = isGood;

    ratingIndex = (ratingIndex + 1) % MAX_RATINGS;

    Serial.printf("Rating recorded: %s (Total stored: %d)\n",
                  isGood ? "GOOD" : "BAD",
                  min(ratingIndex + 1, MAX_RATINGS));

    // TODO: Could transmit rating via LoRa as packetType=2
}

// ===== BUZZER FEEDBACK =====

void WeatherStation::chirpBuzzer()
{
    // Simple tone generation
    tone(BUZZER_PIN, 2000, BUZZER_CHIRP_DURATION);
}
