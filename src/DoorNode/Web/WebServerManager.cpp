#include "WebServerManager.h"
#include "../../../include/DoorNode.h"

WebServerManager::WebServerManager(DoorNode *parent)
    : parent(parent),
      server(nullptr),
      wifiConnected(false),
      loginStartTime(0)
{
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
        server->handleClient();
}

bool WebServerManager::initWiFi()
{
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

    Serial.println("\n  ✗ Station mode failed - WiFi disabled");
    WiFi.mode(WIFI_OFF);
    return false;
}

void WebServerManager::initWebServer()
{
    server = new WebServer(WEB_SERVER_PORT);

    const char *headerkeys[] = {"Cookie"};
    size_t headerkeyssize = sizeof(headerkeys) / sizeof(char *);
    server->collectHeaders(headerkeys, headerkeyssize);

    server->on("/", HTTP_GET, [this]()
               { handleRoot(); });
    server->on("/login", HTTP_POST, [this]()
               { handleLogin(); });
    server->on("/auth-check", HTTP_GET, [this]()
               { handleAuthCheck(); }); // NEW ROUTE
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
    if (!auth.checkAuthentication(server))
    {
        // Check for error param
        bool failed = server->hasArg("error");
        String html = WebPageRenderer::renderLoginPage(failed);
        server->send(200, "text/html", html);
        return;
    }

    RoomData data;
    RoomState state;
    if (!getRoomData(data, state))
    {
        server->send(500, "text/plain", "Internal Error");
        return;
    }

    WebPageRenderer::sendHomePage(server, data, state, auth.isAdmin(server));
}

void WebServerManager::handleLogin()
{
    String username = server->arg("username");
    String password = server->arg("password");

    // 1. Local Admin (Instant)
    if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD)
    {
        auth.setAuthCookie(server, true);
        server->sendHeader("Location", "/");
        server->send(302, "text/plain", "");
        Serial.println("✓ Admin logged in locally");
        return;
    }

    // 2. Remote Student Auth (Async LoRa)
    if (parent && parent->getLoRa())
    {
        // Store state for the checking loop
        pendingLoginUser = username;
        loginStartTime = millis();

        // Trigger LoRa
        Serial.println("⚡ Queuing LoRaWAN Auth Request...");
        parent->getLoRa()->requestAuth(username, password);

        // Send "Waiting" page that refreshes to /auth-check
        String html = "<html><head><meta http-equiv='refresh' content='1;url=/auth-check'></head>";
        html += "<body style='font-family:Arial;text-align:center;padding:50px;'>";
        html += "<h1>🔄 Authenticating...</h1>";
        html += "<p>Contacting Security via LoRaWAN.</p>";
        html += "<p>Please wait...</p></body></html>";
        server->send(200, "text/html", html);
    }
    else
    {
        server->send(500, "text/plain", "LoRa Module Error");
    }
}

// NEW: Handles the polling logic
void WebServerManager::handleAuthCheck()
{
    if (!parent || !parent->getLoRa())
    {
        server->sendHeader("Location", "/?error=1");
        server->send(302, "text/plain", "");
        return;
    }

    // Check LoRa Status: 0=Pending, 1=Success, 2=Fail
    int status = parent->getLoRa()->getAuthStatus();

    if (status == 0)
    {
        // TIMEOUT check (15s)
        if (millis() - loginStartTime > 15000)
        {
            server->sendHeader("Location", "/?error=timeout");
            server->send(302, "text/plain", "");
            return;
        }

        // Still pending, refresh again in 1s
        String html = "<html><head><meta http-equiv='refresh' content='1'></head>";
        html += "<body style='font-family:Arial;text-align:center;padding:50px;'>";
        html += "<h1>⏳ Waiting for Reply...</h1>";
        html += "<p>Checking credentials...</p></body></html>";
        server->send(200, "text/html", html);
    }
    else if (status == 1)
    {
        // SUCCESS! Grant cookie based on role from LoRa downlink
        int role = parent->getLoRa()->getAuthRole();
        bool isAdmin = (role == 2); // 2=Admin, 1=Student, 0=None
        auth.setAuthCookie(server, isAdmin);

        server->sendHeader("Location", "/");
        server->send(302, "text/plain", "");
        Serial.printf("✓ Remote Auth Successful! Role: %s\n", isAdmin ? "Admin" : "Student");
    }
    else
    {
        // FAIL
        server->sendHeader("Location", "/?error=1");
        server->send(302, "text/plain", "");
        Serial.println("✗ Remote Auth Failed");
    }
}

void WebServerManager::handleLogout()
{
    auth.clearAuth(server);
    server->sendHeader("Location", "/");
    server->send(302, "text/plain", "");
}

void WebServerManager::handleToggle()
{
    if (!auth.checkAuthentication(server))
    {
        server->send(401, "text/plain", "Unauthorized");
        return;
    }

    if (parent)
    {
        parent->togglePasswordMode(!parent->isPasswordVisible());
    }
    server->sendHeader("Location", "/");
    server->send(302, "text/plain", "");
}

void WebServerManager::handleEnroll() { /* Same as before */ }
void WebServerManager::handleDelete() { /* Same as before */ }
void WebServerManager::handleDeleteAll() { /* Same as before */ }
void WebServerManager::handleList() { /* Same as before */ }
void WebServerManager::handleNotFound() { server->send(404, "text/plain", "404"); }

bool WebServerManager::getRoomData(RoomData &data, RoomState &state)
{
    if (!parent)
        return false;

    data.roomId = ROOM_ID;
    data.currentOccupancy = parent->getCurrentOccupancy();
    data.maxOccupancy = 20;
    data.comfortScore = parent->getComfortScore();
    data.comfortLevel = parent->getComfortLevel().c_str();
    data.temperature = parent->getTemperature();
    data.humidity = parent->getHumidity();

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