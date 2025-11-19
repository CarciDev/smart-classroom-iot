/**
 * WebServerManager.h
 *
 * WiFi and web server management
 */

#ifndef WEB_SERVER_MANAGER_H
#define WEB_SERVER_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "AuthMiddleware.h"
#include "WebPageRenderer.h"
#include "../Display/StatusDisplay.h"
#include "../Schedule/StateManager.h"

// WiFi Configuration - Station Mode Only
#define WIFI_STATION_SSID "phone"        // Change to your WiFi network
#define WIFI_STATION_PASSWORD "carci707" // Change to your WiFi password
#define WEB_SERVER_PORT 80

// Forward declaration for DoorNode (circular dependency resolution)
class DoorNode;

class WebServerManager
{
public:
    WebServerManager(DoorNode *parent);
    ~WebServerManager();

    // Initialize WiFi and web server
    bool begin();

    // Handle client requests (call in loop)
    void handleClient();

    // Get server URL
    String getServerURL() const { return webServerURL; }

    // Check if WiFi is connected
    bool isConnected() const { return wifiConnected; }

    // Get auth middleware
    AuthMiddleware *getAuth() { return &auth; }

    // Check if user is authenticated
    bool isAuthenticated() { return auth.checkAuthentication(server); }
    bool isUserAdmin() { return auth.isAdmin(server); }

private:
    DoorNode *parent;
    WebServer *server;
    AuthMiddleware auth;
    bool wifiConnected;
    String webServerURL;

    // WiFi initialization
    bool initWiFi();
    void initWebServer();

    // Route handlers (delegates to parent DoorNode methods)
    void handleRoot();
    void handleLogin();
    void handleToggle();
    void handleEnroll();
    void handleDelete();
    void handleDeleteAll();
    void handleList();
    void handleLogout();
    void handleNotFound();

    // Helper to get room data from parent
    bool getRoomData(RoomData &data, RoomState &state);
};

#endif // WEB_SERVER_MANAGER_H
