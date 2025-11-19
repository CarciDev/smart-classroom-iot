/**
 * ComfortCalculator.cpp
 *
 * Implementation of comfort calculation utilities
 */

#include "ComfortCalculator.h"

String ComfortCalculator::getComfortLevel(uint8_t score)
{
    if (score >= 85)
        return "Excellent";
    if (score >= 70)
        return "Good";
    if (score >= 50)
        return "Fair";
    return "Poor";
}

String ComfortCalculator::getComfortLevel(float temp, float humidity)
{
    uint8_t score = calculateComfortScore(temp, humidity);
    return getComfortLevel(score);
}

uint8_t ComfortCalculator::calculateComfortScore(float temp, float humidity)
{
    float tempScore = calculateTempScore(temp);
    float humidityScore = calculateHumidityScore(humidity);

    // Average the two scores
    return (uint8_t)((tempScore + humidityScore) / 2.0);
}

float ComfortCalculator::calculateTempScore(float temp)
{
    if (temp >= TEMP_OPTIMAL_MIN && temp <= TEMP_OPTIMAL_MAX)
    {
        return 100.0; // Perfect temperature
    }
    else if (temp < TEMP_OPTIMAL_MIN)
    {
        // Too cold
        float diff = TEMP_OPTIMAL_MIN - temp;
        return max(0.0f, 100.0f - (diff * 10.0f)); // -10 points per degree
    }
    else
    {
        // Too hot
        float diff = temp - TEMP_OPTIMAL_MAX;
        return max(0.0f, 100.0f - (diff * 15.0f)); // -15 points per degree (heat worse)
    }
}

float ComfortCalculator::calculateHumidityScore(float humidity)
{
    if (humidity >= HUMIDITY_OPTIMAL_MIN && humidity <= HUMIDITY_OPTIMAL_MAX)
    {
        return 100.0; // Perfect humidity
    }
    else if (humidity < HUMIDITY_OPTIMAL_MIN)
    {
        // Too dry
        float diff = HUMIDITY_OPTIMAL_MIN - humidity;
        return max(0.0f, 100.0f - (diff * 2.0f)); // -2 points per %
    }
    else
    {
        // Too humid
        float diff = humidity - HUMIDITY_OPTIMAL_MAX;
        return max(0.0f, 100.0f - (diff * 2.5f)); // -2.5 points per %
    }
}
