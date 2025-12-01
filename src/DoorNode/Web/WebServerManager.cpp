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
    server->on("/admin", HTTP_GET, [this]()
               { handleAdminDashboard(); });
    server->on("/login", HTTP_POST, [this]()
               { handleLogin(); });
    server->on("/auth-check", HTTP_GET, [this]()
               { handleAuthCheck(); });
    server->on("/logout", HTTP_POST, [this]()
               { handleLogout(); });
    server->on("/notifications", HTTP_GET, [this]()
               { handleNotifications(); });
    server->on("/dismiss-notification", HTTP_POST, [this]()
               { handleDismissNotification(); });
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
    server->on("/next-fp-id", HTTP_GET, [this]()
               { handleNextFpId(); });
    server->on("/api/password", HTTP_GET, [this]()
               { handleGetPassword(); });
    server->on("/api/password", HTTP_POST, [this]()
               { handleSetPassword(); });
    server->on("/api/refresh-schedule", HTTP_POST, [this]()
               { handleRefreshSchedule(); });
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

        // Send "Waiting" page with spinner that refreshes to /auth-check
        String html = WebPageRenderer::renderLoRaWaitingPage("Authenticating");
        html.replace("</head>", "<meta http-equiv='refresh' content='1;url=/auth-check'></head>");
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

        // Still pending, refresh again in 1s with spinner
        String html = WebPageRenderer::renderLoRaWaitingPage("Waiting for Reply");
        html.replace("</head>", "<meta http-equiv='refresh' content='1'></head>");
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

void WebServerManager::handleAdminDashboard()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden - Admin Access Only");
        return;
    }

    String html = WebPageRenderer::renderAdminDashboard();
    server->send(200, "text/html", html);
}

void WebServerManager::handleEnroll()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden");
        return;
    }

    if (!server->hasArg("id") || !server->hasArg("username"))
    {
        server->send(400, "text/plain", "Missing parameters");
        return;
    }

    uint8_t id = server->arg("id").toInt();
    String username = server->arg("username");

    // Start enrollment (this is BLOCKING - waits for user to complete fingerprint scans)
    bool success = false;
    if (parent)
    {
        success = parent->enrollFingerprint(id, username);
    }

    // Send response AFTER enrollment completes
    if (success)
    {
        server->send(200, "text/plain", "Enrollment completed successfully");
    }
    else
    {
        server->send(500, "text/plain", "Enrollment failed");
    }
}

void WebServerManager::handleDelete()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden");
        return;
    }

    if (!server->hasArg("id"))
    {
        server->send(400, "text/plain", "Missing ID");
        return;
    }

    uint8_t id = server->arg("id").toInt();

    if (parent)
    {
        parent->deleteFingerprint(id);
    }

    String html = WebPageRenderer::renderDeletePage(id);
    server->send(200, "text/html", html);
}

void WebServerManager::handleDeleteAll()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden");
        return;
    }

    if (parent)
    {
        parent->deleteAllFingerprints();
    }

    server->sendHeader("Location", "/admin");
    server->send(302, "text/plain", "");
}

void WebServerManager::handleList()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden");
        return;
    }

    // Send header with loading message first
    server->setContentLength(CONTENT_LENGTH_UNKNOWN);
    server->send(200, "text/html", "");

    String html = WebPageRenderer::getHTMLHeader("Enrolled Fingerprints");
    html += "<div class='container'>";
    html += "<h1>📋 Enrolled Fingerprints</h1>";
    html += "<div class='loading-container'>";
    html += "<div class='spinner'></div>";
    html += "<p>Loading fingerprint list... This may take a moment.</p>";
    html += "</div>";
    html += "<div id='fp-list' style='display:none;'></div>";
    html += "<script>";
    html += "setTimeout(function(){";
    html += "document.querySelector('.loading-container').style.display='none';";
    html += "document.getElementById('fp-list').style.display='block';";
    html += "document.getElementById('fp-list').innerHTML=`";

    server->sendContent(html);

    // Get fingerprint list (this is the slow part)
    String fpList = "";
    if (parent)
    {
        fpList = parent->listFingerprints();
    }

    html = fpList;
    html += "`;}, 500);</script>";
    html += "<p style='text-align:center;margin-top:20px;'><a href='/admin' style='color:#2196F3;text-decoration:none;font-weight:bold;'>← Back to Dashboard</a></p>";
    html += "</div>";
    html += WebPageRenderer::getHTMLFooter();

    server->sendContent(html);
}

void WebServerManager::handleNextFpId()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden");
        return;
    }

    uint8_t nextId = 0;
    if (parent)
    {
        nextId = parent->getNextAvailableFingerprintId();
    }

    if (nextId == 0)
    {
        server->send(500, "application/json", "{\"error\":\"No available slots or sensor error\"}");
    }
    else
    {
        String response = "{\"nextId\":" + String(nextId) + "}";
        server->send(200, "application/json", response);
    }
}

void WebServerManager::handleNotifications()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "application/json", "{\"error\": \"Forbidden - Admin Access Only\"}");
        return;
    }

    if (!parent || !parent->getNotificationManager())
    {
        server->send(500, "application/json", "{\"error\": \"Notification manager not available\"}");
        return;
    }

    // Get all logs from notification manager
    NotificationLog logs[20];
    int logCount = parent->getNotificationManager()->getAllLogs(logs, 20);

    // Build JSON response
    String json = "{\"logs\":[";
    for (int i = 0; i < logCount; i++)
    {
        if (i > 0)
            json += ",";
        json += "{";
        json += "\"type\":" + String(logs[i].type) + ",";
        json += "\"message\":\"" + String(logs[i].message) + "\",";
        json += "\"timestamp\":" + String(logs[i].timestamp) + ",";
        json += "\"active\":" + String(logs[i].active ? "true" : "false");
        json += "}";
    }
    json += "]}";

    server->send(200, "application/json", json);
}

void WebServerManager::handleDismissNotification()
{
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "text/plain", "Forbidden - Admin Access Only");
        return;
    }

    if (parent)
    {
        parent->dismissActiveNotification();
    }

    server->send(200, "text/plain", "OK");
}

void WebServerManager::handleGetPassword()
{
    // Require admin authentication
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "application/json", "{\"error\":\"Forbidden - Admin Access Only\"}");
        return;
    }

    if (!parent || !parent->getPasswordManager())
    {
        server->send(500, "application/json", "{\"error\":\"Password manager not available\"}");
        return;
    }

    // Reveal the current password (admin-only operation)
    String currentPassword = parent->getPasswordManager()->revealPassword();
    bool isDefault = parent->getPasswordManager()->isDefaultPassword();

    String json = "{";
    json += "\"password\":\"" + currentPassword + "\",";
    json += "\"isDefault\":" + String(isDefault ? "true" : "false");
    json += "}";

    server->send(200, "application/json", json);
    Serial.println("  ℹ️  Admin revealed door password via API");
}

void WebServerManager::handleSetPassword()
{
    // Require admin authentication
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "application/json", "{\"error\":\"Forbidden - Admin Access Only\"}");
        return;
    }

    if (!parent || !parent->getPasswordManager())
    {
        server->send(500, "application/json", "{\"error\":\"Password manager not available\"}");
        return;
    }

    // Get new password from request body
    if (!server->hasArg("password"))
    {
        server->send(400, "application/json", "{\"error\":\"Missing 'password' parameter\"}");
        return;
    }

    String newPassword = server->arg("password");

    // Validate and set the new password
    if (!parent->getPasswordManager()->isValidPassword(newPassword))
    {
        server->send(400, "application/json", "{\"error\":\"Invalid password format. Must be exactly 6 digits (000000-999999)\"}");
        return;
    }

    if (parent->getPasswordManager()->setPassword(newPassword))
    {
        String json = "{";
        json += "\"success\":true,";
        json += "\"message\":\"Password updated successfully\"";
        json += "}";
        server->send(200, "application/json", json);
        Serial.printf("  ✓ Admin updated door password to: %s\n", newPassword.c_str());
    }
    else
    {
        server->send(500, "application/json", "{\"error\":\"Failed to save password to storage\"}");
        Serial.println("  ✗ Failed to update door password");
    }
}

void WebServerManager::handleRefreshSchedule()
{
    // Require admin authentication for schedule refresh
    if (!auth.checkAuthentication(server) || !auth.isAdmin(server))
    {
        server->send(403, "application/json", "{\"error\":\"Forbidden - Admin Access Only\"}");
        return;
    }

    if (!parent)
    {
        server->send(500, "application/json", "{\"error\":\"Door node not available\"}");
        return;
    }

    // Force immediate schedule refresh from Firebase
    parent->forceScheduleRefresh();

    String json = "{";
    json += "\"success\":true,";
    json += "\"message\":\"Schedule refreshed successfully\"";
    json += "}";

    server->send(200, "application/json", json);
    Serial.println("  ✓ Admin triggered schedule refresh via API");
}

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