/**
 * StatusDisplay.h
 *
 * Renders room status display mode
 */

#ifndef STATUS_DISPLAY_H
#define STATUS_DISPLAY_H

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"
#include "../../../include/CommonTypes.h"

// Room data structure for status display
struct RoomData
{
    const char *roomId;
    int currentOccupancy;
    int maxOccupancy;
    int comfortScore;
    const char *comfortLevel;
    float temperature;
    float humidity;
    const char *nextClass;
    bool doorOpen;
    unsigned long dataAge;
    bool wifiConnected;
    bool passwordVisible;
    String webServerURL;
    const char *notificationMessage;  // Latest notification message (nullptr if none)
};

class StatusDisplay
{
public:
    StatusDisplay(ThinkInk_270_Tricolor_Z70 *display);

    // Render status mode screen
    void render(const RoomData &data);

private:
    ThinkInk_270_Tricolor_Z70 *display;

    void drawHeader(const char *roomId);
    void drawQRCodeGrid(const char *url);
    void drawOccupancy(int current, int max);
    void drawComfort(int score, const char *level);
    void drawEnvironment(float temp, float humidity);
    void drawNextClass(const char *nextClass);
    void drawNotificationMessage(const char *message);
    void drawFooter(bool doorOpen, unsigned long dataAge);
};

#endif // STATUS_DISPLAY_H
