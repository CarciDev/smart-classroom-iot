/**
 * RTC DS1307 Test for Door Node
 *
 * Tests the DS1307 Real-Time Clock module with I2C interface
 *
 * Pin Configuration:
 * - SDA: GPIO 21
 * - SCL: GPIO 27
 *
 * Expected Behavior:
 * 1. Detects RTC module at I2C address 0x68
 * 2. Reads current time from RTC
 * 3. Tests time setting functionality
 * 4. Verifies battery backup operation
 * 5. Prints time every second
 */

#include <Arduino.h>
#include <Wire.h>
#include "RTClib.h"

// I2C Pin Definitions
#define I2C_SDA 21
#define I2C_SCL 19

// RTC object
RTC_DS1307 rtc;

// Track if RTC was found
bool rtcFound = false;

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=================================");
    Serial.println("   RTC DS1307 Test - Door Node");
    Serial.println("=================================\n");

    // Initialize I2C
    Serial.println("Initializing I2C bus...");
    Serial.printf("SDA: GPIO %d, SCL: GPIO %d\n", I2C_SDA, I2C_SCL);
    Wire.begin(I2C_SDA, I2C_SCL);
    Serial.println("✓ I2C initialized");

    delay(500);

    // Scan for I2C devices
    Serial.println("\nScanning I2C bus...");
    int devicesFound = 0;
    for (byte address = 1; address < 127; address++)
    {
        Wire.beginTransmission(address);
        byte error = Wire.endTransmission();

        if (error == 0)
        {
            Serial.printf("✓ I2C device found at 0x%02X\n", address);
            devicesFound++;
        }
    }

    if (devicesFound == 0)
    {
        Serial.println("✗ No I2C devices found!");
        Serial.println("\nTroubleshooting:");
        Serial.println("- Check SDA/SCL wiring (GPIO 21/27)");
        Serial.println("- Verify RTC module power (3.3V or 5V)");
        Serial.println("- Check for loose connections");
        Serial.println("- Ensure CR2032 battery is installed");
    }
    else
    {
        Serial.printf("\n✓ Found %d I2C device(s)\n", devicesFound);
    }

    // Initialize RTC
    Serial.println("\nInitializing RTC DS1307...");
    if (!rtc.begin())
    {
        Serial.println("✗ RTC initialization FAILED!");
        Serial.println("\nPossible causes:");
        Serial.println("- RTC not connected to I2C bus");
        Serial.println("- Wrong I2C address (should be 0x68)");
        Serial.println("- Faulty RTC module");
        rtcFound = false;
    }
    else
    {
        Serial.println("✓ RTC initialized successfully");
        rtcFound = true;

        // Check if RTC is running
        if (!rtc.isrunning())
        {
            Serial.println("\n⚠ RTC is NOT running!");
            Serial.println("Setting time to compile time...");

            // Set to compile time
            rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
            Serial.println("✓ Time set to compile time");
        }
        else
        {
            Serial.println("✓ RTC is running");
        }

        // Read current time
        DateTime now = rtc.now();
        Serial.println("\nCurrent RTC Time:");
        Serial.printf("Date: %04d-%02d-%02d\n", now.year(), now.month(), now.day());
        Serial.printf("Time: %02d:%02d:%02d\n", now.hour(), now.minute(), now.second());
        Serial.printf("Day of week: %d (0=Sunday)\n", now.dayOfTheWeek());
        Serial.printf("Unix timestamp: %ld\n", now.unixtime());

        // Test time setting
        Serial.println("\nTesting time set functionality...");
        DateTime testTime(2025, 11, 18, 14, 30, 0); // Nov 18, 2025, 14:30:00
        rtc.adjust(testTime);
        delay(100);
        DateTime readBack = rtc.now();

        if (readBack.year() == 2025 && readBack.month() == 11 && readBack.day() == 18)
        {
            Serial.println("✓ Time set/read test: PASS");
        }
        else
        {
            Serial.println("✗ Time set/read test: FAIL");
        }

        // Restore compile time
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }

    Serial.println("\n=================================");
    Serial.println("Test Results:");
    Serial.println("=================================");
    Serial.printf("I2C bus: %s\n", devicesFound > 0 ? "PASS" : "FAIL");
    Serial.printf("RTC detection: %s\n", rtcFound ? "PASS" : "FAIL");
    if (rtcFound)
    {
        Serial.printf("RTC running: %s\n", rtc.isrunning() ? "PASS" : "FAIL");
    }
    Serial.println("=================================\n");

    if (rtcFound)
    {
        Serial.println("RTC will print time every second...\n");
    }
    else
    {
        Serial.println("Fix RTC issues and reboot to test.\n");
    }
}

void loop()
{
    if (!rtcFound)
    {
        delay(5000);
        return;
    }

    // Print current time every second
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 1000)
    {
        lastPrint = millis();

        DateTime now = rtc.now();

        // Format: 2025-11-18 14:30:45 (Monday)
        char buffer[50];
        sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
                now.year(), now.month(), now.day(),
                now.hour(), now.minute(), now.second());

        const char *days[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        Serial.printf("RTC Time: %s (%s)\n", buffer, days[now.dayOfTheWeek()]);
    }

    // Test battery backup every 30 seconds
    static unsigned long lastBatteryTest = 0;
    if (millis() - lastBatteryTest > 30000)
    {
        lastBatteryTest = millis();

        Serial.println("\n--- Battery Backup Test ---");
        Serial.println("To test battery backup:");
        Serial.println("1. Note current time");
        Serial.println("2. Disconnect USB power");
        Serial.println("3. Wait 10 seconds");
        Serial.println("4. Reconnect USB power");
        Serial.println("5. Check if time is correct");
        Serial.println("✓ If time is correct, battery is working");
        Serial.println("✗ If time reset, battery may be dead\n");
    }
}
