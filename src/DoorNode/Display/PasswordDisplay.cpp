/**
 * PasswordDisplay.cpp
 *
 * Implementation of password display mode
 */

#include "PasswordDisplay.h"
#include "../Utils/DisplayUtils.h"
#include "QRCodeGenerator.h"

PasswordDisplay::PasswordDisplay(ThinkInk_270_Tricolor_Z70 *display)
    : display(display)
{
}

void PasswordDisplay::render(const char *roomId,
                             const char *pin,
                             int secondsRemaining,
                             bool wifiConnected,
                             const String &webServerURL)
{
    Serial.println("  📋 Rendering: PASSWORD mode");

    // === HEADER ===
    display->setTextSize(1);
    display->setTextColor(EPD_RED);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(roomId, 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 5, 4);
    display->print(roomId);

    DisplayUtils::centerText(display, "DOOR ACCESS", 4, 1, EPD_BLACK);
    DisplayUtils::drawDivider(display, 15);

    // === LARGE PIN CODE ===
    display->setTextSize(4);
    DisplayUtils::centerText(display, pin, 32, 4, EPD_BLACK);

    display->setTextSize(1);
    DisplayUtils::centerText(display, "Room Access Code", 70, 1, EPD_BLACK);

    // === COUNTDOWN TIMER ===
    char countdown[32];
    snprintf(countdown, sizeof(countdown), "Clears in %ds", secondsRemaining);
    DisplayUtils::centerText(display, countdown, 84, 1, EPD_RED);

    DisplayUtils::drawDivider(display, 96);

    // === QR CODE SECTION REMOVED ===
    // User requested cleaner UI without QR code on password screen
    // if (wifiConnected) { ... }
}
