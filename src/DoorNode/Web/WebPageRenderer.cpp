/**
 * WebPageRenderer.cpp
 *
 * Implementation of HTML page generation
 */

#include "WebPageRenderer.h"
#include "../Display/StatusDisplay.h"
#include "../Schedule/StateManager.h"

String WebPageRenderer::getHTMLHeader(const String &title, int refreshSeconds)
{
    String html = "<!DOCTYPE html><html><head>";
    html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
    html += "<meta charset='utf-8'>";

    if (refreshSeconds > 0)
    {
        // Disable auto-refresh to prevent UI glitches
        // html += "<meta http-equiv='refresh' content='" + String(refreshSeconds) + "'>";
    }

    html += "<title>" + title + "</title>";
    html += getStylesheet();
    html += "</head><body>";

    return html;
}

String WebPageRenderer::getHTMLFooter()
{
    return "</body></html>";
}

String WebPageRenderer::getStylesheet()
{
    return "<style>"
           "body{font-family:Arial,sans-serif;margin:0;padding:20px;background:#f0f0f0;}"
           ".container{max-width:800px;margin:auto;background:white;padding:30px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1);}"
           "h1{color:#333;text-align:center;margin-bottom:10px;}"
           "h2{color:#666;text-align:center;margin-top:0;font-weight:normal;}"
           "h3{color:#2196F3;border-bottom:2px solid #2196F3;padding-bottom:5px;margin-top:30px;}"
           ".status{padding:15px;margin:20px 0;border-radius:5px;text-align:center;font-size:18px;font-weight:bold;}"
           ".available{background:#4CAF50;color:white;}"
           ".in-session{background:#9C27B0;color:white;}"
           ".warning{background:#FF9800;color:white;}"
           ".alert{background:#F44336;color:white;}"
           ".no-signal{background:#757575;color:white;}"
           ".info{background:#E3F2FD;padding:15px;border-radius:5px;margin:15px 0;}"
           ".info p{margin:8px 0;}"
           ".info strong{color:#1976D2;}"
           "button{width:100%;padding:15px;margin:10px 0;border:none;border-radius:5px;font-size:16px;"
           "cursor:pointer;font-weight:bold;transition:all 0.3s;}"
           "button:hover{transform:translateY(-2px);box-shadow:0 6px 12px rgba(0,0,0,0.2);}"
           ".btn-secondary{background:linear-gradient(135deg,#868f96 0%,#596164 100%);}"
           ".btn-password{background:#2196F3;color:white;font-size:18px;}"
           ".btn-enroll{background:#4CAF50;color:white;animation:pulse-green 2s infinite;}"
           ".btn-delete{background:#F44336;color:white;animation:pulse-red 2s infinite;}"
           ".btn-list{background:#9C27B0;color:white;}"
           ".btn-logout{background:#757575;color:white;}"
           "@keyframes pulse-green{0%,100%{box-shadow:0 0 0 0 rgba(76,175,80,0.7);}50%{box-shadow:0 0 0 10px rgba(76,175,80,0);}}"
           "@keyframes pulse-red{0%,100%{box-shadow:0 0 0 0 rgba(244,67,54,0.7);}50%{box-shadow:0 0 0 10px rgba(244,67,54,0);}}"
           "input,select{width:100%;padding:12px;margin:5px 0;border:1px solid #ddd;border-radius:5px;"
           "box-sizing:border-box;font-size:16px;}"
           "label{display:block;margin-top:15px;color:#666;font-weight:bold;}"
           ".form-group{margin:20px 0;}"
           ".badge{display:inline-block;padding:5px 10px;border-radius:3px;font-size:12px;font-weight:bold;margin-left:10px;}"
           ".badge-admin{background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);color:white;padding:5px 15px;border-radius:20px;font-size:0.8em;margin-left:10px;}"
           ".badge-student{background:linear-gradient(135deg,#42e695 0%,#3bb2b8 100%);color:white;padding:5px 15px;border-radius:20px;font-size:0.8em;margin-left:10px;}"
           ".grid{display:grid;grid-template-columns:1fr 1fr;gap:20px;margin:20px 0;}"
           ".card{background:#f9f9f9;padding:15px;border-radius:5px;border:2px solid #ddd;}"
           ".card h4{margin-top:0;color:#2196F3;}"
           ".error{background:#FFEBEE;color:#C62828;padding:15px;border-radius:5px;margin:15px 0;border-left:4px solid #F44336;}"
           ".success{background:#E8F5E9;color:#2E7D32;padding:15px;border-radius:5px;margin:15px 0;border-left:4px solid #4CAF50;}"
           ".login-box{max-width:400px;margin:100px auto;}"
           "</style>";
}

String WebPageRenderer::getRoomStatusBadge(RoomState state)
{
    String statusClass, statusText;

    switch (state)
    {
    case STATE_AVAILABLE:
        statusClass = "available";
        statusText = "✓ Available";
        break;
    case STATE_IN_SESSION:
        statusClass = "in-session";
        statusText = "📚 Class in Session";
        break;
    case STATE_WARNING:
        statusClass = "warning";
        statusText = "⚠ Warning - Uncomfortable";
        break;
    case STATE_ALERT:
        statusClass = "alert";
        statusText = "🚨 Alert - Poor Conditions";
        break;
    case STATE_NO_SIGNAL:
        statusClass = "no-signal";
        statusText = "⚫ No Signal";
        break;
    default:
        statusClass = "no-signal";
        statusText = "Unknown";
    }

    return "<div class='status " + statusClass + "'>" + statusText + "</div>";
}

String WebPageRenderer::renderLoginPage(bool failed)
{
    String html = getHTMLHeader("Door Node - Login");
    html += "<div class='login-box'>";
    html += "<h1>🚪 Door Node</h1>";
    html += "<h2>Room Access Login</h2>";
    html += "<p style='color: #555; margin-bottom: 20px;'>Admin or Student Login</p>";

    if (failed)
    {
        html += "<div class='error'>❌ Invalid User ID or password</div>";
    }

    html += getLoginForm(failed);
    html += "</div>";
    html += getHTMLFooter();

    return html;
}

String WebPageRenderer::getLoginForm(bool failed)
{
    return "<form method='POST' action='/login'>"
           "<div class='form-group'>"
           "<label>User ID</label>"
           "<input type='text' name='username' required autofocus placeholder='e.g., 40247907'>"
           "</div>"
           "<div class='form-group'>"
           "<label>Password</label>"
           "<input type='password' name='password' required>"
           "</div>"
           "<button type='submit' class='btn-password'>Login</button>"
           "</form>";
}

void WebPageRenderer::sendHomePage(WebServer *server, const RoomData &data, RoomState state, bool isAdmin)
{
    server->setContentLength(CONTENT_LENGTH_UNKNOWN);
    server->send(200, "text/html", "");

    String chunk = getHTMLHeader("Door Node - Room " + String(data.roomId), 10);
    server->sendContent(chunk);

    chunk = "<div class='container'>";
    chunk += "<h1>🚪 Door Node</h1>";
    chunk += "<h2>Room " + String(data.roomId);

    if (isAdmin)
    {
        chunk += " <span class='badge badge-admin'>ADMIN</span>";
    }
    else
    {
        chunk += " <span class='badge badge-student'>STUDENT</span>";
    }

    chunk += "</h2>";
    server->sendContent(chunk);

    chunk = getRoomStatusBadge(state);
    server->sendContent(chunk);

    chunk = getRoomInfoSection(data);
    server->sendContent(chunk);

    // User controls (Password toggle) - Available to ALL authenticated users
    chunk = getUserControlsSection(data.passwordVisible, isAdmin);
    server->sendContent(chunk);

    if (isAdmin)
    {
        chunk = getFingerprintManagementSection();
        server->sendContent(chunk);
    }

    // Logout button for all authenticated users
    chunk = "<form method='POST' action='/logout' style='margin-top: 20px;'>";
    chunk += "<button type='submit' class='btn-secondary'>🚪 Logout</button>";
    chunk += "</form>";
    chunk += "</div>";
    chunk += getHTMLFooter();
    server->sendContent(chunk);
}

String WebPageRenderer::getRoomInfoSection(const RoomData &data)
{
    String html = "<h3>📊 Room Information</h3>";
    html += "<div class='info'>";
    html += "<p><strong>Occupancy:</strong> " + String(data.currentOccupancy) + "/" + String(data.maxOccupancy) + " people</p>";
    html += "<p><strong>Comfort Score:</strong> " + String(data.comfortScore) + "% (" + String(data.comfortLevel) + ")</p>";
    html += "<p><strong>Temperature:</strong> " + String(data.temperature, 1) + "°C</p>";
    html += "<p><strong>Humidity:</strong> " + String(data.humidity, 1) + "%</p>";
    html += "<p><strong>Next Class:</strong> " + String(data.nextClass) + "</p>";
    html += "<p><strong>Door:</strong> " + String(data.doorOpen ? "🔓 OPEN" : "🔒 CLOSED") + "</p>";

    if (data.dataAge > 0)
    {
        unsigned long seconds = data.dataAge / 1000;
        if (seconds < 60)
            html += "<p><strong>Data Age:</strong> " + String(seconds) + "s ago</p>";
        else if (seconds < 3600)
            html += "<p><strong>Data Age:</strong> " + String(seconds / 60) + "m ago</p>";
        else
            html += "<p><strong>Data Age:</strong> " + String(seconds / 3600) + "h ago</p>";
    }

    html += "</div>";

    return html;
}

String WebPageRenderer::getUserControlsSection(bool passwordVisible, bool isAdmin)
{
    String html = "<h3>🔧 Controls</h3>";
    html += "<form method='POST' action='/toggle'>";
    html += "<button type='submit' class='btn-password'>";
    html += passwordVisible ? "🔒 Hide Password" : "🔓 Show Password on Display";
    html += "</button>";
    html += "</form>";
    return html;
}

String WebPageRenderer::getFingerprintManagementSection()
{
    return "<h3>👆 Fingerprint Management</h3>"
           "<div class='grid'>"
           "<div class='card'>"
           "<h4>➕ Enroll New</h4>"
           "<form method='POST' action='/enroll'>"
           "<label>Student Name</label>"
           "<input type='text' name='username' required placeholder='John Doe'>"
           "<label>Fingerprint ID (1-127)</label>"
           "<input type='number' name='id' min='1' max='127' required>"
           "<button type='submit' class='btn-enroll'>Enroll Fingerprint</button>"
           "</form>"
           "</div>"
           "<div class='card'>"
           "<h4>🗑️ Delete Existing</h4>"
           "<form method='POST' action='/delete'>"
           "<label>Fingerprint ID</label>"
           "<input type='number' name='id' min='1' max='127' required>"
           "<button type='submit' class='btn-delete'>Delete Fingerprint</button>"
           "</form>"
           "</div>"
           "</div>"
           "<div class='grid'>"
           "<form method='GET' action='/list'>"
           "<button type='submit' class='btn-list'>📋 View All Enrolled Fingerprints</button>"
           "</form>"
           "<form method='POST' action='/delete-all' onsubmit='return confirm(\"Are you sure you want to delete ALL fingerprints? This cannot be undone.\");'>"
           "<button type='submit' class='btn-delete' style='background:#D32F2F;'>⚠️ Delete ALL Fingerprints</button>"
           "</form>"
           "</div>";
}

String WebPageRenderer::renderEnrollPage(uint8_t id, const String &username)
{
    String html = getHTMLHeader("Enrolling Fingerprint #" + String(id), 15);
    html += "<div class='container'>";
    html += "<h1>👆 Enrolling Fingerprint</h1>";
    html += "<div class='info' style='text-align:center;'>";
    html += "<p style='font-size:24px;margin:20px 0;'><strong>Student:</strong> " + username + "</p>";
    html += "<p style='font-size:24px;'><strong>Slot ID:</strong> #" + String(id) + "</p>";
    html += "</div>";
    html += "<div class='success'>";
    html += "<h3 style='margin-top:0;'>💡 Follow LED Instructions:</h3>";
    html += "<ol style='font-size:16px;line-height:1.8;'>";
    html += "<li><strong>BLUE LED</strong> - Place finger on sensor</li>";
    html += "<li><strong>LED OFF</strong> - Remove finger</li>";
    html += "<li><strong>PURPLE LED</strong> - Place SAME finger again</li>";
    html += "<li><strong>BLUE FLASHING</strong> - Success! ✓</li>";
    html += "<li><strong>RED FLASHING</strong> - Failed, try again ✗</li>";
    html += "</ol>";
    html += "</div>";
    html += "<p style='text-align:center;color:#666;margin-top:30px;'>Enrollment in progress on hardware...</p>";
    html += "<p style='text-align:center;'><a href='/' style='color:#2196F3;text-decoration:none;font-weight:bold;'>← Return to Dashboard</a></p>";
    html += "</div>";
    html += getHTMLFooter();

    return html;
}

String WebPageRenderer::renderDeletePage(uint8_t id)
{
    String html = getHTMLHeader("Delete Fingerprint #" + String(id), 5);
    html += "<div class='container'>";
    html += "<h1>🗑️ Delete Fingerprint</h1>";
    html += "<div class='info' style='text-align:center;'>";
    html += "<p style='font-size:24px;'><strong>Deleting Slot ID:</strong> #" + String(id) + "</p>";
    html += "</div>";
    html += "<div class='success'>";
    html += "<p style='text-align:center;font-size:18px;'>✓ Fingerprint deleted successfully!</p>";
    html += "</div>";
    html += "<p style='text-align:center;color:#666;'>Redirecting to dashboard...</p>";
    html += "</div>";
    html += getHTMLFooter();

    return html;
}

String WebPageRenderer::renderListPage(const String &fingerprintList)
{
    String html = getHTMLHeader("Enrolled Fingerprints");
    html += "<div class='container'>";
    html += "<h1>📋 Enrolled Fingerprints</h1>";
    html += "<div class='info'>";
    html += fingerprintList.length() > 0 ? fingerprintList : "<p>No fingerprints enrolled yet.</p>";
    html += "</div>";
    html += "<p style='text-align:center;'><a href='/' style='color:#2196F3;text-decoration:none;font-weight:bold;'>← Return to Dashboard</a></p>";
    html += "</div>";
    html += getHTMLFooter();

    return html;
}
