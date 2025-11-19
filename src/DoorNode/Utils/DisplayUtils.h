/**
 * DisplayUtils.h
 *
 * Utility functions for display rendering and text formatting
 */

#ifndef DISPLAY_UTILS_H
#define DISPLAY_UTILS_H

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"

class DisplayUtils
{
public:
    // Center text on display
    static void centerText(ThinkInk_270_Tricolor_Z70 *display,
                           const char *text,
                           int16_t y,
                           uint8_t textSize,
                           uint16_t color);

    // Format time string from RTC
    static String formatTime(const char *timeStr);

    // Format data age (for "Updated Xs ago")
    static void formatDataAge(unsigned long millisAge, char *buffer, size_t bufferSize);

    // Draw horizontal divider line
    static void drawDivider(ThinkInk_270_Tricolor_Z70 *display, int16_t y);
};

#endif // DISPLAY_UTILS_H
