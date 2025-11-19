/**
 * WebServerManager.cpp
 *
 * Implementation of web server management with complete HTML interface
 */

#include "WebServerManager.h"
#include "../../../include/DoorNode.h"

// Admin credentials (defined in AuthMiddleware.h)
// ADMIN_USERNAME and ADMIN_PASSWORD are used from AuthMiddleware.h

WebServerManager::WebServerManager(DoorNode *parent)
    : parent(parent),
      server(nullptr),
      wifiConnected(false)
{
    // Seed random for session token generation
    // CRITICAL: Don't use GPIO 0 - it's FINGERPRINT_TX!
    // Use GPIO 35 (EPD_BUSY) or micros() for entropy instead
    randomSeed(micros());
}

WebServerManager::~WebServerManager()
{
    if (server)
        delete server;
}

bool WebServerManager::begin()
{
    Serial.println("\n=== Initializing WiFi ===");
    wifiConnected = initWiFi();

    if (wifiConnected)
    {
        initWebServer();
        Serial.printf("  ✓ Web server: %s\n", webServerURL.c_str());
    }
    else
    {
        Serial.println("  ✗ WiFi initialization failed");
    }

    return wifiConnected;
}

void WebServerManager::handleClient()
{
    if (server)
    {
        server->handleClient();
    }
}

bool WebServerManager::initWiFi()
{
    // Station mode only - connect to existing WiFi network
    Serial.println("  → Attempting Station mode...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_STATION_SSID, WIFI_STATION_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20)
    {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        IPAddress IP = WiFi.localIP();
        webServerURL = "http://" + IP.toString();
        Serial.printf("\n  ✓ Connected: %s\n", IP.toString().c_str());
        return true;
    }

    // Failed to connect - disable WiFi completely
    Serial.println("\n  ✗ Station mode failed - WiFi disabled");
    Serial.println("  ℹ Check SSID/password and try again");
    WiFi.mode(WIFI_OFF);
    return false;
}

void WebServerManager::initWebServer()
{
    server = new WebServer(WEB_SERVER_PORT);

    // Collect headers needed for authentication
    const char *headerkeys[] = {"Cookie"};
    size_t headerkeyssize = sizeof(headerkeys) / sizeof(char *);
    server->collectHeaders(headerkeys, headerkeyssize);

    // Register routes
    server->on("/", HTTP_GET, [this]()
               { handleRoot(); });
    server->on("/login", HTTP_POST, [this]()
               { handleLogin(); });
    server->on("/logout", HTTP_POST, [this]()
               { handleLogout(); });
    server->on("/toggle", HTTP_POST, [this]()
               { handleToggle(); });
    server->on("/enroll", HTTP_POST, [this]()
               { handleEnroll(); });
    server->on("/delete", HTTP_POST, [this]()
               { handleDelete(); });
    server->on("/delete-all", HTTP_POST, [this]()
               { handleDeleteAll(); });
    server->on("/list", HTTP_GET, [this]()
               { handleList(); });
    server->onNotFound([this]()
                       { handleNotFound(); });

    server->begin();
    Serial.println("  ✓ Web server started");
}

void WebServerManager::handleRoot()
{
    // Check authentication - require login for main page
    if (!auth.checkAuthentication(server))
    {
        String html = WebPageRenderer::renderLoginPage(false);
        server->send(200, "text/html", html);
        return;
    }

    // Get room data from parent
    RoomData data;
    RoomState state;

    if (!getRoomData(data, state))
    {
        server->send(500, "text/plain", "Error: Unable to retrieve room data");
        return;
    }

    // Render home page
    bool isAdmin = auth.isAdmin(server);
    WebPageRenderer::sendHomePage(server, data, state, isAdmin);
}

void WebServerManager::handleLogin()
{
    String username = server->arg("username");
    String password = server->arg("password");

    bool isAdmin = false;
    bool validCredentials = false;

    // Check admin credentials
    if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD)
    {
        isAdmin = true;
        validCredentials = true;
        Serial.println("  ✓ Admin login successful");
    }
    // Check student credentials
    else if (username == STUDENT_USERNAME && password == STUDENT_PASSWORD)
    {
        isAdmin = false;
        validCredentials = true;
        Serial.println("  ✓ Student login successful");
    }

    if (validCredentials)
    {
        // Set session token and admin flag
        auth.setAuthCookie(server, isAdmin);

        // Use JavaScript redirect with delay to ensure cookie is set
        String html = "<!DOCTYPE html><html><head>"
                      "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                      "<script>"
                      "setTimeout(function(){ window.location.href='/'; }, 500);"
                      "</script>"
                      "</head><body style='font-family: Arial, sans-serif; text-align: center; padding-top: 50px;'>"
                      "<h2 style='color: #4CAF50;'>✓ Login successful!</h2>"
                      "<p>Redirecting to dashboard...</p>"
                      "<p><a href='/' style='color: #2196F3; text-decoration: none; border: 1px solid #2196F3; padding: 10px 20px; border-radius: 5px; display: inline-block; margin-top: 20px;'>Click here if not redirected</a></p>"
                      "</body></html>";
        server->send(200, "text/html", html);
    }
    else
    {
        String html = WebPageRenderer::renderLoginPage(true);
        server->send(401, "text/html", html);
        Serial.println("  ✗ Login failed");
    }
}

void WebServerManager::handleLogout()
{
    auth.clearAuth(server);
    server->sendHeader("Location", "/");
    server->sendHeader("Cache-Control", "no-cache");
    server->send(302, "text/plain", "");
    Serial.println("  ✓ User logged out");
}

void WebServerManager::handleToggle()
{
    // Allow any authenticated user (Student or Admin) to toggle the password display
    if (!auth.checkAuthentication(server))
    {
        server->send(403, "text/plain", "Forbidden - Login required");
        return;
    }

    // Toggle password display through parent
    if (parent)
    {
        bool currentlyVisible = parent->isPasswordVisible();
        parent->togglePasswordMode(!currentlyVisible);
        Serial.printf("  ✓ Password display toggled: %s\n", !currentlyVisible ? "ON" : "OFF");
    }

    server->sendHeader("Location", "/");
    server->sendHeader("Cache-Control", "no-cache");
    server->send(302, "text/plain", "");
}

void WebServerManager::handleEnroll()
{
    if (!auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden - Admin access required");
        return;
    }

    if (!server->hasArg("id") || !server->hasArg("username"))
    {
        server->send(400, "text/plain", "Bad Request - Missing id or username");
        return;
    }

    uint8_t id = server->arg("id").toInt();
    String username = server->arg("username");

    if (id < 1 || id > 127)
    {
        server->send(400, "text/plain", "Bad Request - ID must be between 1 and 127");
        return;
    }

    // Render enrollment page
    String html = WebPageRenderer::renderEnrollPage(id, username);
    server->send(200, "text/html", html);

    // Start enrollment process in background
    Serial.printf("  → Starting enrollment for ID #%d (%s)\n", id, username.c_str());

    if (parent)
    {
        // Non-blocking - enrollment happens via fingerprint sensor
        parent->enrollFingerprint(id, username);
    }
}

void WebServerManager::handleDelete()
{
    if (!auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden - Admin access required");
        return;
    }

    if (!server->hasArg("id"))
    {
        server->send(400, "text/plain", "Bad Request - Missing id");
        return;
    }

    uint8_t id = server->arg("id").toInt();

    if (id < 1 || id > 127)
    {
        server->send(400, "text/plain", "Bad Request - ID must be between 1 and 127");
        return;
    }

    // Delete fingerprint through parent
    bool success = false;
    if (parent)
    {
        success = parent->deleteFingerprint(id);
    }

    if (success)
    {
        Serial.printf("  ✓ Fingerprint #%d deleted\n", id);
        String html = WebPageRenderer::renderDeletePage(id);
        server->send(200, "text/html", html);
    }
    else
    {
        Serial.printf("  ✗ Failed to delete fingerprint #%d\n", id);
        server->send(500, "text/plain", "Error: Failed to delete fingerprint");
    }
}

void WebServerManager::handleDeleteAll()
{
    if (!auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden - Admin access required");
        return;
    }

    bool success = false;
    if (parent)
    {
        success = parent->deleteAllFingerprints();
    }

    if (success)
    {
        server->sendHeader("Location", "/list");
        server->sendHeader("Cache-Control", "no-cache");
        server->send(302, "text/plain", "");
    }
    else
    {
        server->send(500, "text/plain", "Error: Failed to delete all fingerprints");
    }
}

void WebServerManager::handleList()
{
    // Require authentication for listing
    if (!auth.checkAuthentication(server))
    {
        server->send(403, "text/plain", "Forbidden - Login required");
        return;
    }

    // Get fingerprint list from parent
    String fingerprintList = "<p>Unable to retrieve fingerprint list</p>";

    if (parent)
    {
        fingerprintList = parent->listFingerprints();
    }

    String html = WebPageRenderer::renderListPage(fingerprintList);
    server->send(200, "text/html", html);
}

void WebServerManager::handleNotFound()
{
    server->send(404, "text/plain", "404 Not Found");
}

bool WebServerManager::getRoomData(RoomData &data, RoomState &state)
{
    if (!parent)
        return false;

    // Populate room data from parent DoorNode
    data.roomId = "H967"; // From config
    data.currentOccupancy = parent->getCurrentOccupancy();
    data.maxOccupancy = 20; // From config
    data.comfortScore = parent->getComfortScore();
    data.comfortLevel = parent->getComfortLevel().c_str();
    data.temperature = parent->getTemperature();
    data.humidity = parent->getHumidity();

    // Get next class
    char nextClassBuf[64];
    parent->getNextClass(nextClassBuf, sizeof(nextClassBuf));
    data.nextClass = nextClassBuf;

    data.doorOpen = parent->isDoorOpen();
    data.dataAge = parent->getDataAge();
    data.wifiConnected = wifiConnected;
    data.passwordVisible = parent->isPasswordVisible();
    data.webServerURL = webServerURL;

    state = parent->getRoomState();

    return true;
}
