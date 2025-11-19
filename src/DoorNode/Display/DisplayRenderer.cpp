/**
 * DisplayRenderer.cpp
 *
 * Implementation of display rendering controller
 */

#include "DisplayRenderer.h"

DisplayRenderer::DisplayRenderer()
    : display(nullptr),
      passwordDisplay(nullptr),
      statusDisplay(nullptr)
{
}

DisplayRenderer::~DisplayRenderer()
{
    if (display)
        delete display;
    if (passwordDisplay)
        delete passwordDisplay;
    if (statusDisplay)
        delete statusDisplay;
}

bool DisplayRenderer::begin()
{
    Serial.println("\n=== Initializing E-Ink Display ===");

    display = new ThinkInk_270_Tricolor_Z70(EPD_MOSI, EPD_SCK, EPD_DC,
                                            EPD_RESET, EPD_CS, SRAM_CS, EPD_BUSY);

    display->begin(THINKINK_TRICOLOR);
    display->clearBuffer();
    Serial.println("  ✓ Display initialized (clearing...)");

    display->display(); // Initial clear (~15 seconds)
    Serial.println("  ✓ Display ready");

    delay(500); // Stabilization

    // Create display mode renderers
    passwordDisplay = new PasswordDisplay(display);
    statusDisplay = new StatusDisplay(display);

    return true;
}

void DisplayRenderer::renderPassword(const char *roomId,
                                     const char *pin,
                                     int secondsRemaining,
                                     bool wifiConnected,
                                     const String &webServerURL)
{
    Serial.println("  🖥️  Updating display (PASSWORD mode)...");

    display->clearBuffer();
    passwordDisplay->render(roomId, pin, secondsRemaining, wifiConnected, webServerURL);
    display->display(); // Blocking ~15 seconds

    Serial.println("  ✓ Display updated");
}

void DisplayRenderer::renderStatus(const RoomData &data)
{
    Serial.println("  🖥️  Updating display (STATUS mode)...");

    display->clearBuffer();
    statusDisplay->render(data);
    display->display(); // Blocking ~15 seconds

    Serial.println("  ✓ Display updated");
}
