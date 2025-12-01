#ifndef WEB_SERVER_MANAGER_H
#define WEB_SERVER_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "AuthMiddleware.h"
#include "WebPageRenderer.h"
#include "../Display/StatusDisplay.h"
#include "../Schedule/StateManager.h"

// WiFi Configuration
#define WIFI_STATION_SSID "phone"
#define WIFI_STATION_PASSWORD "carci707"
#define WEB_SERVER_PORT 80

class DoorNode;

class WebServerManager
{
public:
    WebServerManager(DoorNode *parent);
    ~WebServerManager();

    bool begin();
    void handleClient();
    String getServerURL() const { return webServerURL; }
    bool isConnected() const { return wifiConnected; }
    AuthMiddleware *getAuth() { return &auth; }
    bool isAuthenticated() { return auth.checkAuthentication(server); }
    bool isUserAdmin() { return auth.isAdmin(server); }

private:
    DoorNode *parent;
    WebServer *server;
    AuthMiddleware auth;
    bool wifiConnected;
    String webServerURL;

    // Track the user currently trying to log in
    String pendingLoginUser;
    unsigned long loginStartTime;

    bool initWiFi();
    void initWebServer();

    // Routes
    void handleRoot();
    void handleAdminDashboard();
    void handleLogin();
    void handleAuthCheck();
    void handleToggle();
    void handleEnroll();
    void handleDelete();
    void handleDeleteAll();
    void handleList();
    void handleNextFpId();
    void handleLogout();
    void handleNotifications();
    void handleDismissNotification();
    void handleGetPassword();
    void handleSetPassword();
    void handleRefreshSchedule();
    void handleNotFound();

    bool getRoomData(RoomData &data, RoomState &state);
};

#endif