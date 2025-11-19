/**
 * PasswordDisplay.h
 *
 * Renders password/PIN display mode
 */

#ifndef PASSWORD_DISPLAY_H
#define PASSWORD_DISPLAY_H

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"

class PasswordDisplay
{
public:
    PasswordDisplay(ThinkInk_270_Tricolor_Z70 *display);

    // Render password mode screen
    void render(const char *roomId,
                const char *pin,
                int secondsRemaining,
                bool wifiConnected,
                const String &webServerURL);

private:
    ThinkInk_270_Tricolor_Z70 *display;
};

#endif // PASSWORD_DISPLAY_H
