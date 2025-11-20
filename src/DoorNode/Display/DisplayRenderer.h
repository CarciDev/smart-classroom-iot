/**
 * DisplayRenderer.h
 *
 * High-level display controller that manages display hardware
 * and coordinates display mode rendering
 */

#ifndef DISPLAY_RENDERER_H
#define DISPLAY_RENDERER_H

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"
#include "PasswordDisplay.h"
#include "StatusDisplay.h"
#include "../../../include/CommonTypes.h"

// Display pins
#define EPD_MOSI 13
#define EPD_SCK 4
#define EPD_DC 25
#define EPD_CS 15
#define EPD_RESET 12
#define EPD_BUSY 35
#define SRAM_CS -1

class DisplayRenderer
{
public:
    DisplayRenderer();
    ~DisplayRenderer();

    // Initialize e-ink display hardware
    bool begin();

    // Render password mode
    void renderPassword(const char *roomId,
                        const char *pin,
                        int secondsRemaining,
                        bool wifiConnected,
                        const String &webServerURL);

    // Render status mode
    void renderStatus(const RoomData &data);

    // Get display pointer for direct access if needed
    ThinkInk_270_Tricolor_Z70 *getDisplay() { return display; }

private:
    ThinkInk_270_Tricolor_Z70 *display;
    PasswordDisplay *passwordDisplay;
    StatusDisplay *statusDisplay;
};

#endif // DISPLAY_RENDERER_H
