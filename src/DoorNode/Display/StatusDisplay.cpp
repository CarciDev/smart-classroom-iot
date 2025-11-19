/**
 * StatusDisplay.cpp
 *
 * Implementation of status display mode
 */

#include "StatusDisplay.h"
#include "../Utils/DisplayUtils.h"
#include "QRCodeGenerator.h"

StatusDisplay::StatusDisplay(ThinkInk_270_Tricolor_Z70 *display)
    : display(display)
{
}

void StatusDisplay::render(const RoomData &data)
{
    Serial.println("  📋 Rendering: STATUS mode");

    drawHeader(data.roomId);
    drawOccupancy(data.currentOccupancy, data.maxOccupancy);
    drawComfort(data.comfortScore, data.comfortLevel);
    drawEnvironment(data.temperature, data.humidity);
    drawNextClass(data.nextClass);
    drawFooter(data.doorOpen, data.dataAge);

    // QR code bottom right
    if (data.wifiConnected)
    {
        int qrSize = QRCodeGenerator::getQRCodeSize(data.webServerURL.c_str());
        QRCodeGenerator::drawQRCode(display, 264 - qrSize - 10, 172 - qrSize - 10,
                                    data.webServerURL.c_str());
    }
}

void StatusDisplay::drawHeader(const char *roomId)
{
    // Room ID (top right, red)
    display->setTextSize(1);
    display->setTextColor(EPD_RED);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(roomId, 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 5, 4);
    display->print(roomId);

    DisplayUtils::centerText(display, "ROOM STATUS", 4, 1, EPD_BLACK);
    DisplayUtils::drawDivider(display, 15);
}

void StatusDisplay::drawOccupancy(int current, int max)
{
    DisplayUtils::centerText(display, "OCCUPANCY", 28, 1, EPD_BLACK);

    char occStr[16];
    snprintf(occStr, sizeof(occStr), "%d/%d", current, max);
    DisplayUtils::centerText(display, occStr, 40, 3, EPD_BLACK);
}

void StatusDisplay::drawComfort(int score, const char *level)
{
    DisplayUtils::centerText(display, "COMFORT LEVEL", 68, 1, EPD_BLACK);

    char comfortStr[32];
    snprintf(comfortStr, sizeof(comfortStr), "%d - %s", score, level);

    uint16_t color = (score < 60) ? EPD_RED : EPD_BLACK;
    DisplayUtils::centerText(display, comfortStr, 80, 2, color);
}

void StatusDisplay::drawEnvironment(float temp, float humidity)
{
    DisplayUtils::drawDivider(display, 102);

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);

    // Temperature (left)
    display->setCursor(20, 110);
    display->print("TEMP");
    display->setTextSize(2);
    display->setCursor(20, 120);
    display->print(temp, 1);
    display->setTextSize(1);
    display->setCursor(68, 126);
    display->print("C");

    // Humidity (right)
    display->setTextSize(1);
    display->setCursor(150, 110);
    display->print("HUMIDITY");
    display->setTextSize(2);
    display->setCursor(150, 120);
    display->print(humidity, 0);
    display->setTextSize(1);
    display->setCursor(180, 126);
    display->print("%");
}

void StatusDisplay::drawNextClass(const char *nextClass)
{
    DisplayUtils::drawDivider(display, 140);

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);
    display->setCursor(10, 148);
    display->print("NEXT CLASS");

    display->setCursor(10, 160);
    display->print(nextClass);
}

void StatusDisplay::drawFooter(bool doorOpen, unsigned long dataAge)
{
    DisplayUtils::drawDivider(display, 172);

    display->setTextSize(1);
    display->setTextColor(EPD_BLACK);

    // Door status (left)
    display->setCursor(10, 180);
    display->print(doorOpen ? "[DOOR: OPEN]" : "[DOOR: CLOSED]");

    // Data age (right)
    char ageStr[32];
    if (dataAge == 0)
    {
        strcpy(ageStr, "No data");
    }
    else
    {
        DisplayUtils::formatDataAge(dataAge, ageStr, sizeof(ageStr));
    }

    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(ageStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor(264 - w - 10, 180);
    display->print(ageStr);
}
