/**
 * WebPageRenderer.h
 *
 * Generates HTML pages for web interface
 * Separates presentation from logic
 */

#ifndef WEB_PAGE_RENDERER_H
#define WEB_PAGE_RENDERER_H

#include <Arduino.h>
#include "../Display/StatusDisplay.h"
#include "../Schedule/StateManager.h"

#include <WebServer.h>

class WebPageRenderer
{
public:
    // Generate complete HTML pages
    static String renderLoginPage(bool failed = false);
    static void sendHomePage(WebServer *server, const RoomData &data, RoomState state, bool isAdmin);
    static String renderAdminDashboard();
    static String renderDeletePage(uint8_t id);
    static String renderLoRaWaitingPage(const String &action);

    // HTML components (public for streaming)
    static String getHTMLHeader(const String &title, int refreshSeconds = 0);
    static String getHTMLFooter();

private:
    // Private HTML components
    static String getStylesheet();
    static String getRoomStatusBadge(RoomState state);
    static String getLoginForm(bool failed);
    static String getRoomInfoSection(const RoomData &data);
    static String getUserControlsSection(bool passwordVisible, bool isAdmin);
};

#endif // WEB_PAGE_RENDERER_H
