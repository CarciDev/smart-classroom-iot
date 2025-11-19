/**
 * DisplayUtils.cpp
 *
 * Implementation of display utility functions
 */

#include "DisplayUtils.h"

void DisplayUtils::centerText(ThinkInk_270_Tricolor_Z70 *display,
                              const char *text,
                              int16_t y,
                              uint8_t textSize,
                              uint16_t color)
{
    int16_t x1, y1;
    uint16_t w, h;

    display->setTextSize(textSize);
    display->setTextColor(color);
    display->getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

    int16_t x = (264 - w) / 2; // Center on 264px width
    display->setCursor(x, y);
    display->print(text);
}

String DisplayUtils::formatTime(const char *timeStr)
{
    // timeStr format from Nano: "YYYY-MM-DD HH:MM:SS"
    // Extract just the time portion
    if (strlen(timeStr) >= 19)
    {
        return String(timeStr + 11); // Skip to HH:MM:SS
    }
    return String(timeStr);
}

void DisplayUtils::formatDataAge(unsigned long millisAge, char *buffer, size_t bufferSize)
{
    unsigned long seconds = millisAge / 1000;

    if (seconds < 60)
    {
        snprintf(buffer, bufferSize, "Updated %lus ago", seconds);
    }
    else if (seconds < 3600)
    {
        snprintf(buffer, bufferSize, "Updated %lum ago", seconds / 60);
    }
    else
    {
        snprintf(buffer, bufferSize, "Updated %luh ago", seconds / 3600);
    }
}

void DisplayUtils::drawDivider(ThinkInk_270_Tricolor_Z70 *display, int16_t y)
{
    display->drawLine(0, y, 264, y, EPD_BLACK);
}
