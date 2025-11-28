/**
 * NanoController.h
 *
 * Interface for communicating with Arduino Nano RTC/RGB controller
 * Uses Serial communication
 */

#ifndef NANO_CONTROLLER_H
#define NANO_CONTROLLER_H

#include <Arduino.h>
#include <HardwareSerial.h>

class NanoController
{
public:
    NanoController(HardwareSerial *serial) : nanoSerial(serial) {}

    /**
     * Initialize serial communication with Nano
     * Call this in setup()
     * @param baud Baud rate (default 9600)
     * @param rxPin RX pin (default 21)
     * @param txPin TX pin (default 22)
     */
    bool begin(unsigned long baud = 9600, int8_t rxPin = 21, int8_t txPin = 22)
    {
        nanoSerial->begin(baud, SERIAL_8N1, rxPin, txPin);
        delay(1000); // Wait for Nano to boot

        // Test connection
        return ping();
    }

    /**
     * Set RGB LED color
     * @param r Red (0-255)
     * @param g Green (0-255)
     * @param b Blue (0-255)
     */
    bool setRGB(uint8_t r, uint8_t g, uint8_t b)
    {
        char cmd[32];
        sprintf(cmd, "RGB:%d,%d,%d\n", r, g, b);
        nanoSerial->print(cmd);
        return waitForResponse("OK", 1000);
    }

    /**
     * Get current time from RTC
     * @param buffer Buffer to store time string (min 20 chars)
     * @return true if successful
     */
    bool getTime(char *buffer, size_t bufferSize)
    {
        nanoSerial->print("TIME:GET\n");

        String response = readResponse(1000);
        if (response.startsWith("TIME:"))
        {
            strncpy(buffer, response.c_str() + 5, bufferSize - 1);
            buffer[bufferSize - 1] = '\0';
            return true;
        }
        return false;
    }

    /**
     * Get Unix timestamp from RTC
     * @return Unix timestamp (seconds since 1970) or 0 if failed
     */
    unsigned long getUnixTime()
    {
        nanoSerial->print("TIME:UNIX\n");
        String response = readResponse(1000);
        if (response.startsWith("UNIX:"))
        {
            return strtoul(response.c_str() + 5, NULL, 10);
        }
        return 0;
    }

    /**
     * Set RTC time
     * @param timestamp Unix timestamp
     */
    bool setTime(unsigned long timestamp)
    {
        char cmd[32];
        sprintf(cmd, "TIME:SET,%lu\n", timestamp);
        nanoSerial->print(cmd);
        return waitForResponse("OK", 1000);
    }

    /**
     * Check if Nano is responding
     */
    bool ping()
    {
        nanoSerial->print("PING\n");
        return waitForResponse("PONG", 1000);
    }

    /**
     * Play a tone on the buzzer
     * @param frequency Frequency in Hz (20-20000)
     * @param duration Duration in ms (1-10000)
     */
    bool playBuzzer(int frequency, int duration)
    {
        char cmd[32];
        sprintf(cmd, "BUZZ:%d,%d\n", frequency, duration);
        nanoSerial->print(cmd);
        return waitForResponse("OK", 1000);
    }

    /**
     * Stop the buzzer
     */
    bool stopBuzzer()
    {
        nanoSerial->print("BUZZ:OFF\n");
        return waitForResponse("OK", 1000);
    }

private:
    HardwareSerial *nanoSerial;

    /**
     * Read response from Nano with timeout
     */
    String readResponse(unsigned long timeout)
    {
        unsigned long start = millis();
        String response = "";

        while (millis() - start < timeout)
        {
            if (nanoSerial->available())
            {
                char c = nanoSerial->read();
                if (c == '\n' || c == '\r')
                {
                    if (response.length() > 0)
                    {
                        return response;
                    }
                }
                else
                {
                    response += c;
                }
            }
            delay(1);
        }
        return response;
    }

    /**
     * Wait for specific response
     */
    bool waitForResponse(const char *expected, unsigned long timeout)
    {
        String response = readResponse(timeout);
        return response.indexOf(expected) >= 0;
    }
};

#endif // NANO_CONTROLLER_H
