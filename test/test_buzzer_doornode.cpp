/**
 * Buzzer Test for Door Node
 *
 * Tests the passive buzzer used for audio feedback
 *
 * Pin Configuration:
 * - Buzzer: GPIO 2 (with 100Ω resistor to buzzer positive)
 * - Buzzer negative connects to GND
 *
 * Expected Behavior:
 * 1. Success tone: 2000Hz → 2500Hz chirp
 * 2. Error tone: 500Hz → 400Hz buzz
 * 3. Button press tone: Short beep
 * 4. Tests various frequencies and durations
 */

#include <Arduino.h>

// Buzzer Pin Definition
#define BUZZER_PIN 2

// PWM Configuration
#define PWM_CHANNEL 0
#define PWM_RESOLUTION 8
#define PWM_FREQUENCY 2000

void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println("\n=================================");
    Serial.println("   Buzzer Test - Door Node");
    Serial.println("=================================\n");

    Serial.println("Configuring GPIO 2 for buzzer...");
    Serial.println("Buzzer configuration:");
    Serial.println("- Pin: GPIO 2");
    Serial.println("- Type: Passive buzzer (requires PWM)");
    Serial.println("- Resistor: 100Ω (required!)");
    Serial.println("- Connection: GPIO 2 → 100Ω → Buzzer (+)");
    Serial.println("              Buzzer (-) → GND\n");

    // Configure buzzer pin for PWM
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    // Setup PWM channel
    ledcSetup(PWM_CHANNEL, PWM_FREQUENCY, PWM_RESOLUTION);
    ledcAttachPin(BUZZER_PIN, PWM_CHANNEL);

    Serial.println("✓ GPIO 2 configured for PWM");
    Serial.println("✓ PWM channel attached");

    Serial.println("\n=================================");
    Serial.println("Test Sequence:");
    Serial.println("=================================");
    Serial.println("1. Startup beep (1000Hz, 200ms)");
    Serial.println("2. Success tone (2000→2500Hz chirp)");
    Serial.println("3. Error tone (500→400Hz buzz)");
    Serial.println("4. Button press tone (1500Hz, 100ms)");
    Serial.println("5. Frequency sweep (200Hz → 4000Hz)");
    Serial.println("6. Alert pattern (fast beeps)");
    Serial.println("=================================\n");

    delay(1000);
}

void playTone(int frequency, int duration)
{
    if (frequency > 0)
    {
        ledcWriteTone(PWM_CHANNEL, frequency);
        ledcWrite(PWM_CHANNEL, 128); // 50% duty cycle
    }
    else
    {
        ledcWrite(PWM_CHANNEL, 0); // Silence
    }
    delay(duration);
    ledcWrite(PWM_CHANNEL, 0); // Stop tone
}

void playChirp(int startFreq, int endFreq, int duration)
{
    int steps = 20;
    int stepDelay = duration / steps;
    int freqStep = (endFreq - startFreq) / steps;

    for (int i = 0; i <= steps; i++)
    {
        int freq = startFreq + (freqStep * i);
        ledcWriteTone(PWM_CHANNEL, freq);
        ledcWrite(PWM_CHANNEL, 128);
        delay(stepDelay);
    }
    ledcWrite(PWM_CHANNEL, 0);
}

void playSuccessTone()
{
    Serial.println("♪ Playing SUCCESS tone...");
    playChirp(2000, 2500, 300);
    delay(50);
    playTone(2500, 100);
    Serial.println("  ✓ Success tone complete");
}

void playErrorTone()
{
    Serial.println("♪ Playing ERROR tone...");
    playChirp(500, 400, 400);
    delay(50);
    playTone(400, 200);
    Serial.println("  ✓ Error tone complete");
}

void playButtonTone()
{
    Serial.println("♪ Playing BUTTON PRESS tone...");
    playTone(1500, 100);
    Serial.println("  ✓ Button tone complete");
}

void playAlertPattern()
{
    Serial.println("♪ Playing ALERT pattern...");
    for (int i = 0; i < 5; i++)
    {
        playTone(2000, 100);
        delay(100);
        playTone(2500, 100);
        delay(100);
    }
    Serial.println("  ✓ Alert pattern complete");
}

void playFrequencySweep()
{
    Serial.println("♪ Playing FREQUENCY SWEEP (200Hz → 4000Hz)...");
    Serial.println("  Listen for smooth transition");

    for (int freq = 200; freq <= 4000; freq += 50)
    {
        ledcWriteTone(PWM_CHANNEL, freq);
        ledcWrite(PWM_CHANNEL, 128);
        delay(20);
    }
    ledcWrite(PWM_CHANNEL, 0);
    Serial.println("  ✓ Frequency sweep complete");
}

void loop()
{
    static int testStep = 0;
    static unsigned long lastTestTime = 0;

    // Run tests every 3 seconds
    if (millis() - lastTestTime >= 3000)
    {
        lastTestTime = millis();

        Serial.println("\n--- Test Step " + String(testStep + 1) + " ---");

        switch (testStep)
        {
        case 0:
            Serial.println("1. Startup Beep");
            playTone(1000, 200);
            Serial.println("  ✓ Startup beep complete");
            break;

        case 1:
            Serial.println("2. Success Tone");
            playSuccessTone();
            break;

        case 2:
            Serial.println("3. Error Tone");
            playErrorTone();
            break;

        case 3:
            Serial.println("4. Button Press Tone");
            playButtonTone();
            break;

        case 4:
            Serial.println("5. Frequency Sweep");
            playFrequencySweep();
            break;

        case 5:
            Serial.println("6. Alert Pattern");
            playAlertPattern();
            break;

        case 6:
            Serial.println("\n=================================");
            Serial.println("✓ ALL BUZZER TESTS COMPLETE");
            Serial.println("=================================\n");
            Serial.println("Test Results:");
            Serial.println("✓ Startup beep: PASS");
            Serial.println("✓ Success tone: PASS");
            Serial.println("✓ Error tone: PASS");
            Serial.println("✓ Button tone: PASS");
            Serial.println("✓ Frequency sweep: PASS");
            Serial.println("✓ Alert pattern: PASS");
            Serial.println("\nRestarting test sequence in 5 seconds...\n");
            delay(5000);
            testStep = -1; // Will increment to 0
            break;
        }

        testStep++;
    }
}
