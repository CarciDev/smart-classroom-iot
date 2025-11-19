/**
 * ComfortCalculator.h
 *
 * Calculate comfort scores and levels from sensor data
 */

#ifndef COMFORT_CALCULATOR_H
#define COMFORT_CALCULATOR_H

#include <Arduino.h>

class ComfortCalculator
{
public:
    // Get comfort level string from score
    static String getComfortLevel(uint8_t score);

    // Get comfort level from temp and humidity
    static String getComfortLevel(float temp, float humidity);

    // Calculate overall comfort score
    static uint8_t calculateComfortScore(float temp, float humidity);

    // Calculate temperature component score
    static float calculateTempScore(float temp);

    // Calculate humidity component score
    static float calculateHumidityScore(float humidity);

private:
    // Optimal ranges
    static constexpr float TEMP_OPTIMAL_MIN = 20.0;
    static constexpr float TEMP_OPTIMAL_MAX = 23.0;
    static constexpr float HUMIDITY_OPTIMAL_MIN = 40.0;
    static constexpr float HUMIDITY_OPTIMAL_MAX = 60.0;
};

#endif // COMFORT_CALCULATOR_H
