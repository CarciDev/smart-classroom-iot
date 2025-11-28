/**
 * Arduino Nano - RTC & RGB LED Controller
 *
 * Handles DS1307 RTC and RGB LED control for TTGO LoRa32 Door Node
 * Communicates via Serial with TTGO
 *
 * Hardware:
 * - Arduino Nano
 * - DS1307 RTC Module (I2C: A4=SDA, A5=SCL)
 * - RGB LED (Common Cathode with 220Ω resistors)
 *
 * Pin Connections:
 * DS1307 RTC:
 *   VCC → 5V
 *   GND → GND
 *   SDA → A4
 *   SCL → A5
 *
 * RGB LED (Common Cathode):
 *   Red   → Pin 9  (PWM) through 220Ω
 *   Green → Pin 10 (PWM) through 220Ω
 *   Blue  → Pin 11 (PWM) through 220Ω
 *   GND   → GND
 *
 * Buzzer:
 *   Positive (+) → Pin 8 through 100Ω
 *   Negative (-) → GND
 *
 * Serial to TTGO:
 *   TX (Pin 1) → TTGO RX (GPIO 16 or available)
 *   RX (Pin 0) → TTGO TX (GPIO 17 or available)
 *   GND → GND (shared ground)
 *
 * Protocol:
 * Commands from TTGO:
 *   RGB:R,G,B       - Set RGB color (0-255 each)
 *   TIME:GET        - Request current time
 *   TIME:SET,UNIX   - Set time (Unix timestamp)
 *   BUZZ:FREQ,DUR   - Play buzzer (frequency Hz, duration ms)
 *   BUZZ:OFF        - Stop buzzer
 *   PING            - Check if Nano is alive
 *
 * Responses to TTGO:
 *   TIME:YYYY-MM-DD HH:MM:SS
 *   OK
 *   ERROR:message
 *   PONG
 */

#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>

// RTC object
RTC_DS1307 rtc;

// RGB LED Pins (PWM capable)
#define RGB_RED_PIN 9
#define RGB_GREEN_PIN 10
#define RGB_BLUE_PIN 11

// Buzzer Pin
#define BUZZER_PIN 8

// Serial communication
#define SERIAL_BAUD 9600
#define CMD_BUFFER_SIZE 64

// Command buffer
char cmdBuffer[CMD_BUFFER_SIZE];
uint8_t cmdIndex = 0;

// Current RGB values
uint8_t currentRed = 0;
uint8_t currentGreen = 0;
uint8_t currentBlue = 0;

void setRGB(uint8_t r, uint8_t g, uint8_t b);
void processCommand(char *cmd);

void setup()
{
    // Initialize Serial for TTGO communication
    Serial.begin(SERIAL_BAUD);

    // Initialize RGB LED pins
    pinMode(RGB_RED_PIN, OUTPUT);
    pinMode(RGB_GREEN_PIN, OUTPUT);
    pinMode(RGB_BLUE_PIN, OUTPUT);

    // Initialize Buzzer pin
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    // Turn off LED initially
    setRGB(0, 0, 0);

    // Initialize I2C for RTC
    Wire.begin();

    // Initialize RTC
    if (!rtc.begin())
    {
        Serial.println("ERROR:RTC not found");
        // Flash red LED to indicate error
        for (int i = 0; i < 5; i++)
        {
            setRGB(255, 0, 0);
            delay(200);
            setRGB(0, 0, 0);
            delay(200);
        }
    }
    else
    {
        // Check if RTC is running
        if (!rtc.isrunning())
        {
            // Set to compile time if not running
            rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        }
        Serial.println("OK:Nano ready");

        // Flash green to indicate success
        setRGB(0, 255, 0);
        delay(500);
        setRGB(0, 0, 0);
    }
}

void loop()
{
    // Check for incoming serial commands
    while (Serial.available() > 0)
    {
        char c = Serial.read();

        if (c == '\n' || c == '\r')
        {
            if (cmdIndex > 0)
            {
                cmdBuffer[cmdIndex] = '\0';
                processCommand(cmdBuffer);
                cmdIndex = 0;
            }
        }
        else if (cmdIndex < CMD_BUFFER_SIZE - 1)
        {
            cmdBuffer[cmdIndex++] = c;
        }
    }
}

void processCommand(char *cmd)
{
    // RGB command: RGB:R,G,B
    if (strncmp(cmd, "RGB:", 4) == 0)
    {
        int r, g, b;
        if (sscanf(cmd + 4, "%d,%d,%d", &r, &g, &b) == 3)
        {
            setRGB(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
            Serial.println("OK:RGB set");
        }
        else
        {
            Serial.println("ERROR:Invalid RGB format");
        }
    }

    // Get time: TIME:GET
    else if (strcmp(cmd, "TIME:GET") == 0)
    {
        DateTime now = rtc.now();
        char timeStr[32];
        sprintf(timeStr, "TIME:%04d-%02d-%02d %02d:%02d:%02d",
                now.year(), now.month(), now.day(),
                now.hour(), now.minute(), now.second());
        Serial.println(timeStr);
    }

    // Get Unix timestamp: TIME:UNIX
    else if (strcmp(cmd, "TIME:UNIX") == 0)
    {
        DateTime now = rtc.now();
        unsigned long unixTime = now.unixtime();
        char response[32];
        sprintf(response, "UNIX:%lu", unixTime);
        Serial.println(response);
    }

    // Set time: TIME:SET,UNIX_TIMESTAMP
    else if (strncmp(cmd, "TIME:SET,", 9) == 0)
    {
        unsigned long timestamp = atol(cmd + 9);
        if (timestamp > 0)
        {
            rtc.adjust(DateTime(timestamp));
            Serial.println("OK:Time set");
        }
        else
        {
            Serial.println("ERROR:Invalid timestamp");
        }
    }

    // Ping: PING
    else if (strcmp(cmd, "PING") == 0)
    {
        Serial.println("PONG");
    }

    // Buzzer: BUZZ:FREQ,DURATION or BUZZ:OFF
    else if (strncmp(cmd, "BUZZ:", 5) == 0)
    {
        if (strcmp(cmd + 5, "OFF") == 0)
        {
            noTone(BUZZER_PIN);
            digitalWrite(BUZZER_PIN, LOW);
            Serial.println("OK:Buzzer off");
        }
        else
        {
            int freq, duration;
            if (sscanf(cmd + 5, "%d,%d", &freq, &duration) == 2)
            {
                if (freq > 0 && freq < 20000 && duration > 0 && duration < 10000)
                {
                    tone(BUZZER_PIN, freq, duration);
                    Serial.println("OK:Buzzer activated");
                }
                else
                {
                    Serial.println("ERROR:Invalid frequency or duration");
                }
            }
            else
            {
                Serial.println("ERROR:Invalid buzzer format");
            }
        }
    }

    // Unknown command
    else
    {
        Serial.print("ERROR:Unknown command: ");
        Serial.println(cmd);
    }
}

void setRGB(uint8_t r, uint8_t g, uint8_t b)
{
    currentRed = r;
    currentGreen = g;
    currentBlue = b;

    analogWrite(RGB_RED_PIN, r);
    analogWrite(RGB_GREEN_PIN, g);
    analogWrite(RGB_BLUE_PIN, b);
}
