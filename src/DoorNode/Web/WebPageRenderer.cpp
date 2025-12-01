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
           ".container{max-width:800px;margin:auto;background:white;padding:30px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1);position:relative;}"
           "h1{color:#333;text-align:center;margin-bottom:10px;}"
           "h2{color:#666;text-align:center;margin-top:0;font-weight:normal;}"
           "h3{color:#2196F3;border-bottom:2px solid #2196F3;padding-bottom:5px;margin-top:30px;}"
           ".status{padding:15px;margin:20px 0;border-radius:5px;text-align:center;font-size:18px;font-weight:bold;}"
           ".available{background:#4CAF50;color:white;}"
           ".in-session{background:#9C27B0;color:white;}"
           ".warning{background:#FF9800;color:white;}"
           ".alert{background:#F44336;color:white;}"
           ".no-signal{background:#757575;color:white;}"
           ".availability-badge{position:absolute;top:20px;right:20px;width:120px;height:120px;border-radius:10px;display:flex;flex-direction:column;align-items:center;justify-content:center;box-shadow:0 4px 12px rgba(0,0,0,0.15);}"
           ".availability-badge.available{background:linear-gradient(135deg,#4CAF50 0%,#81C784 100%);}"
           ".availability-badge.in-session{background:linear-gradient(135deg,#9C27B0 0%,#BA68C8 100%);}"
           ".availability-badge.warning{background:linear-gradient(135deg,#FF9800 0%,#FFB74D 100%);}"
           ".availability-badge.alert{background:linear-gradient(135deg,#F44336 0%,#E57373 100%);}"
           ".availability-badge.no-signal{background:linear-gradient(135deg,#757575 0%,#BDBDBD 100%);}"
           ".availability-badge-icon{font-size:48px;}"
           ".availability-badge-text{color:white;font-weight:bold;font-size:13px;margin-top:5px;text-align:center;}"
           ".schedule-timeslot{display:flex;align-items:stretch;margin:10px 0;border-radius:5px;overflow:hidden;box-shadow:0 2px 4px rgba(0,0,0,0.1);}"
           ".schedule-time{background:#2196F3;color:white;padding:10px 15px;min-width:140px;display:flex;flex-direction:column;justify-content:center;font-weight:bold;}"
           ".schedule-details{flex:1;background:#f9f9f9;padding:10px 15px;border-left:3px solid #2196F3;}"
           ".schedule-course{font-weight:bold;color:#333;margin-bottom:3px;}"
           ".schedule-instructor{color:#666;font-size:0.9em;}"
           ".no-schedule{color:#999;font-style:italic;padding:15px;text-align:center;background:#f9f9f9;border-radius:5px;}"
           ".info{background:#E3F2FD;padding:15px;border-radius:5px;margin:15px 0;}"
           ".info p{margin:8px 0;}"
           ".info strong{color:#1976D2;}"
           "button{width:100%;padding:15px;margin:10px 0;border:none;border-radius:5px;font-size:16px;"
           "cursor:pointer;font-weight:bold;transition:all 0.3s;color:white;}"
           "button:hover{transform:translateY(-2px);box-shadow:0 6px 12px rgba(0,0,0,0.2);}"
           ".btn-secondary{background:linear-gradient(135deg,#868f96 0%,#596164 100%);}"
           ".btn-primary{background:#2196F3;color:white;}"
           ".btn-password{background:#2196F3;color:white;font-size:18px;}"
           ".btn-enroll{background:#4CAF50;color:white;animation:pulse-green 2s infinite;}"
           ".btn-delete{background:#F44336;color:white;animation:pulse-red 2s infinite;}"
           ".btn-list{background:#9C27B0;color:white;}"
           ".btn-logout{background:#757575;color:white;}"
           "@keyframes pulse-green{0%,100%{box-shadow:0 0 0 0 rgba(76,175,80,0.7);}50%{box-shadow:0 0 0 10px rgba(76,175,80,0);}}"
           "@keyframes pulse-red{0%,100%{box-shadow:0 0 0 0 rgba(244,67,54,0.7);}50%{box-shadow:0 0 0 10px rgba(244,67,54,0);}}"
           "@keyframes spin{0%{transform:rotate(0deg);}100%{transform:rotate(360deg);}}"
           "@keyframes fadeIn{from{opacity:0;transform:translateY(10px);}to{opacity:1;transform:translateY(0);}}"
           "@keyframes pulse{0%,100%{opacity:1;}50%{opacity:0.6;}}"
           ".enroll-step{transition:all 0.5s ease;}"
           ".enroll-step.active{animation:fadeIn 0.5s ease;}"
           "#enrollment-status{animation:pulse 2s infinite;}"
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
           ".spinner{border:4px solid #f3f3f3;border-top:4px solid #2196F3;border-radius:50%;width:50px;height:50px;"
           "animation:spin 1s linear infinite;margin:20px auto;}"
           ".loading-container{text-align:center;padding:50px;}"
           ".user-row{padding:15px;margin:10px 0;background:#f9f9f9;border-radius:5px;border-left:4px solid #2196F3;"
           "display:flex;justify-content:space-between;align-items:center;}"
           ".user-info{flex:1;}"
           ".user-actions{display:flex;gap:10px;}"
           ".user-actions button{width:auto;padding:8px 15px;margin:0;font-size:14px;}"
           ".modal{display:none;position:fixed;z-index:1000;left:0;top:0;width:100%;height:100%;overflow:auto;"
           "background-color:rgba(0,0,0,0.5);-webkit-overflow-scrolling:touch;}"
           ".modal-content{background:#fff;margin:5% auto;padding:30px;border-radius:10px;width:90%;max-width:500px;"
           "box-shadow:0 4px 20px rgba(0,0,0,0.3);position:relative;animation:fadeIn 0.3s ease;}"
           ".close{color:#aaa;float:right;font-size:28px;font-weight:bold;cursor:pointer;}"
           ".close:hover{color:#000;}"
           "table{width:100%;border-collapse:collapse;margin:20px 0;}"
           "th{background:#2196F3;color:white;padding:12px;text-align:left;}"
           "td{padding:12px;border-bottom:1px solid #ddd;}"
           "tr:hover{background:#f5f5f5;}"
           ".hidden{display:none;}"
           "</style>";
}

String WebPageRenderer::getAvailabilityBadge(RoomState state)
{
    String badgeClass, badgeIcon, badgeText;

    switch (state)
    {
    case STATE_AVAILABLE:
        badgeClass = "available";
        badgeIcon = "✓";
        badgeText = "Available";
        break;
    case STATE_IN_SESSION:
        badgeClass = "in-session";
        badgeIcon = "📚";
        badgeText = "In Session";
        break;
    case STATE_OCCUPIED:
        badgeClass = "occupied";
        badgeIcon = "👤";
        badgeText = "Occupied";
        break;
    case STATE_NO_SIGNAL:
        badgeClass = "no-signal";
        badgeIcon = "⚫";
        badgeText = "No Signal";
        break;
    default:
        badgeClass = "no-signal";
        badgeIcon = "?";
        badgeText = "Unknown";
    }

    String html = "<div class='availability-badge " + badgeClass + "'>";
    html += "<div class='availability-badge-icon'>" + badgeIcon + "</div>";
    html += "<div class='availability-badge-text'>" + badgeText + "</div>";
    html += "</div>";

    return html;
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
    case STATE_OCCUPIED:
        statusClass = "occupied";
        statusText = "👤 Occupied";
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

    // Schedule section
    chunk = "<h3>📅 Class Schedule</h3>";
    chunk += "<div id='schedule-display' class='info'>";
    chunk += "<p style='text-align:center;color:#999;'>Loading schedule...</p>";
    chunk += "</div>";
    chunk += "<script>";
    chunk += "const API_BASE='https://us-central1-smartdoor-system.cloudfunctions.net';";
    chunk += "const dayNames=['Sun','Mon','Tue','Wed','Thu','Fri','Sat'];";
    chunk += "async function loadPageSchedule(){";
    chunk += "const scheduleDiv=document.getElementById('schedule-display');";
    chunk += "try{";
    chunk += "const res=await fetch(API_BASE+'/getSchedule');";
    chunk += "if(!res.ok)throw new Error('HTTP '+res.status);";
    chunk += "const data=await res.json();";
    chunk += "if(!data.schedule||!data.schedule.entries||data.schedule.entries.length===0){";
    chunk += "scheduleDiv.innerHTML='<div class=\"no-schedule\">No classes scheduled</div>';";
    chunk += "return;";
    chunk += "}";
    chunk += "const entries=data.schedule.entries;";
    chunk += "entries.sort((a,b)=>a.dayOfWeek-b.dayOfWeek||a.hour-b.hour||a.minute-b.minute);";
    chunk += "const now=new Date();";
    chunk += "const currentDay=(now.getDay()+6)%7+1;";
    chunk += "const currentMinutes=now.getHours()*60+now.getMinutes();";
    chunk += "let html='';";
    chunk += "let currentDayName='';";
    chunk += "entries.forEach(entry=>{";
    chunk += "const dayName=dayNames[entry.dayOfWeek%7];";
    chunk += "if(dayName!==currentDayName){";
    chunk += "currentDayName=dayName;";
    chunk += "html+=`<h4 style=\"margin:15px 0 10px 0;color:#2196F3;font-size:1.1em;\">${dayName}</h4>`;";
    chunk += "}";
    chunk += "const endHour=Math.floor((entry.hour*60+entry.minute+entry.duration)/60);";
    chunk += "const endMin=(entry.hour*60+entry.minute+entry.duration)%60;";
    chunk += "const classStart=entry.hour*60+entry.minute;";
    chunk += "const classEnd=classStart+entry.duration;";
    chunk += "const isNow=entry.dayOfWeek===currentDay&&currentMinutes>=classStart&&currentMinutes<classEnd;";
    chunk += "const borderColor=isNow?'#9C27B0':'#2196F3';";
    chunk += "const bgColor=isNow?'#F3E5F5':'#f9f9f9';";
    chunk += "html+=`<div class=\"schedule-timeslot\" style=\"${isNow?'box-shadow:0 4px 8px rgba(156,39,176,0.3);':''}\">`;";
    chunk += "html+=`<div class=\"schedule-time\" style=\"background:${borderColor};\">`;";
    chunk += "html+=`<div>${String(entry.hour).padStart(2,'0')}:${String(entry.minute).padStart(2,'0')}</div>`;";
    chunk += "html+=`<div style=\"font-size:0.8em;opacity:0.9;\">to</div>`;";
    chunk += "html+=`<div>${String(endHour).padStart(2,'0')}:${String(endMin).padStart(2,'0')}</div>`;";
    chunk += "html+=`</div>`;";
    chunk += "html+=`<div class=\"schedule-details\" style=\"border-color:${borderColor};background:${bgColor};\">`;";
    chunk += "html+=`<div class=\"schedule-course\">${entry.courseName}${isNow?' <span style=\"color:#9C27B0;font-size:0.9em;\">● NOW</span>':''}</div>`;";
    chunk += "html+=`<div class=\"schedule-instructor\">${entry.instructor}</div>`;";
    chunk += "html+=`<div style=\"font-size:0.85em;color:#999;margin-top:3px;\">${entry.duration} minutes</div>`;";
    chunk += "html+=`</div></div>`;";
    chunk += "});";
    chunk += "scheduleDiv.innerHTML=html;";
    chunk += "}catch(e){";
    chunk += "console.error('Load schedule error:',e);";
    chunk += "scheduleDiv.innerHTML='<div class=\"no-schedule\">Unable to load schedule</div>';";
    chunk += "}}";
    chunk += "loadPageSchedule();";
    chunk += "</script>";
    server->sendContent(chunk);

    // User controls (Password toggle) - Available to ALL authenticated users
    chunk = getUserControlsSection(data.passwordVisible, isAdmin);
    server->sendContent(chunk);

    if (isAdmin)
    {
        chunk = "<h3>👨‍💼 Admin Controls</h3>";
        chunk += "<a href='/admin' style='text-decoration:none;'>";
        chunk += "<button class='btn-primary' style='background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);'>";
        chunk += "🎛️ Admin Dashboard (User & Fingerprint Management)</button></a>";
        chunk += "<p class='info' style='margin-top:10px;'>Manage users, passwords, roles, and fingerprint enrollment from the admin dashboard.</p>";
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

    // Fix potential encoding issues by using plain text for comfort level
    String comfortText = "";
    if (data.comfortScore >= 80)
        comfortText = "Excellent";
    else if (data.comfortScore >= 60)
        comfortText = "Good";
    else if (data.comfortScore >= 40)
        comfortText = "Fair";
    else if (data.comfortScore >= 20)
        comfortText = "Poor";
    else
        comfortText = "Very Poor";

    html += "<p><strong>Comfort Score:</strong> " + String(data.comfortScore) + "% (" + comfortText + ")</p>";
    html += "<p><strong>Temperature:</strong> " + String(data.temperature, 1) + "&deg;C</p>";
    html += "<p><strong>Humidity:</strong> " + String(data.humidity, 1) + "%</p>";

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

String WebPageRenderer::renderLoRaWaitingPage(const String &action)
{
    String html = getHTMLHeader(action);
    html += "<div class='container'>";
    html += "<div class='loading-container'>";
    html += "<div class='spinner'></div>";
    html += "<h1>⏳ " + action + "</h1>";
    html += "<p style='color:#666;font-size:16px;'>Communicating via LoRaWAN...</p>";
    html += "<p style='color:#999;'>This may take a few seconds</p>";
    html += "</div>";
    html += "</div>";
    html += getHTMLFooter();
    return html;
}

String WebPageRenderer::renderAdminDashboard()
{
    String html = getHTMLHeader("Admin Dashboard");
    html += "<div class='container'>";
    html += "<h1>👨‍💼 Admin Dashboard</h1>";
    html += "<h2>User & Fingerprint Management</h2>";

    html += "<div style='display:flex;gap:10px;margin:20px 0;flex-wrap:wrap;'>";
    html += "<button onclick='showSection(\"firebase\")' class='btn-primary' style='flex:1;min-width:150px;'>Firebase Users</button>";
    html += "<button onclick='showSection(\"schedule\")' class='btn-primary' style='flex:1;min-width:150px;background:linear-gradient(135deg,#f093fb 0%,#f5576c 100%);'>Class Schedule</button>";
    html += "<button onclick='showSection(\"password\")' class='btn-primary' style='flex:1;min-width:150px;background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);'>🔐 Door Password</button>";
    html += "<button onclick='showSection(\"notifications\")' class='btn-primary' style='flex:1;min-width:150px;background:linear-gradient(135deg,#FFA726 0%,#FB8C00 100%);'>📢 Notifications</button>";
    html += "<button onclick='showSection(\"fingerprint\")' class='btn-enroll' style='flex:1;min-width:150px;'>Fingerprint Local DB</button>";
    html += "</div>";

    // Firebase Section
    html += "<div id='firebase-section'>";
    html += "<h3>🔥 Firebase User Database</h3>";
    html += "<button onclick='loadUsers()' class='btn-primary'>🔄 Load All Users</button>";
    html += "<button onclick='showAddUserModal()' class='btn-enroll'>➕ Add New User</button>";
    html += "<div id='users-list' style='margin-top:20px;'></div>";
    html += "</div>";

    // Schedule Section
    html += "<div id='schedule-section' class='hidden'>";
    html += "<h3>📅 Class Schedule Management</h3>";
    html += "<div class='info'>";
    html += "<p><strong>Current Schedule</strong></p>";
    html += "<div id='current-schedule'>Loading...</div>";
    html += "</div>";
    html += "<button onclick='loadSchedule()' class='btn-primary'>🔄 Reload Schedule</button>";
    html += "<button onclick='refreshDeviceSchedule()' class='btn-primary' style='background:linear-gradient(135deg,#43e97b 0%,#38f9d7 100%);'>⚡ Force Device Refresh</button>";
    html += "<button onclick='showScheduleEditor()' class='btn-primary' style='background:linear-gradient(135deg,#f093fb 0%,#f5576c 100%);'>✏️ Edit Schedule (JSON)</button>";
    html += "<div style='margin-top:20px;'>";
    html += "<h4>Schedule Format Reference</h4>";
    html += "<pre style='background:#f5f5f5;padding:15px;border-radius:5px;overflow-x:auto;font-size:12px;'>";
    html += "[\n  {\n    \"dayOfWeek\": 1,    // 1=Mon, 2=Tue, ..., 7=Sun\n    \"hour\": 9,          // 0-23\n    \"minute\": 0,        // 0-59\n    \"duration\": 90,     // minutes (max 480)\n    \"courseName\": \"SOEN 422 - Embedded Systems\",  // max 31 chars\n    \"instructor\": \"Dr. Smith\"                      // max 31 chars\n  }\n]";
    html += "</pre>";
    html += "</div>";
    html += "</div>";

    // Door Password Section
    html += "<div id='password-section' class='hidden'>";
    html += "<h3>🔐 Door Password Management</h3>";
    html += "<p class='info'>The door password is stored locally on the device (ESP32 NVS). It persists across reboots and firmware updates.</p>";
    html += "<div class='info' style='background:#fff3cd;border-color:#ffc107;color:#856404;margin-bottom:20px;'>";
    html += "<strong>⚠️ Security Notice:</strong> Only admins can view or change the password. The password is never exposed in public endpoints.";
    html += "</div>";
    html += "<div style='margin:20px 0;'>";
    html += "<h4>Current Password</h4>";
    html += "<div style='display:flex;gap:10px;align-items:center;flex-wrap:wrap;'>";
    html += "<div style='position:relative;flex:1;min-width:200px;'>";
    html += "<input type='password' id='currentPassword' value='••••••' readonly style='width:100%;padding:12px;font-size:18px;letter-spacing:4px;font-weight:bold;border:2px solid #ddd;border-radius:5px;background:#f5f5f5;'>";
    html += "<button onclick='togglePasswordVisibility()' style='position:absolute;right:10px;top:50%;transform:translateY(-50%);background:none;border:none;cursor:pointer;font-size:20px;' title='Show/Hide Password'>👁️</button>";
    html += "</div>";
    html += "<button onclick='loadPassword()' class='btn-primary'>🔄 Load Password</button>";
    html += "</div>";
    html += "<div id='password-status' style='margin-top:10px;font-size:14px;color:#666;'></div>";
    html += "</div>";
    html += "<div style='margin:30px 0;'>";
    html += "<h4>Update Password</h4>";
    html += "<div style='background:#f9f9f9;padding:20px;border-radius:8px;border:1px solid #ddd;'>";
    html += "<div style='margin-bottom:15px;'>";
    html += "<label style='display:block;margin-bottom:5px;font-weight:bold;'>New Password (6 digits)</label>";
    html += "<input type='text' id='newPassword' placeholder='123456' maxlength='6' pattern='[0-9]{6}' style='width:100%;max-width:200px;padding:12px;font-size:18px;letter-spacing:4px;border:2px solid #ddd;border-radius:5px;font-family:monospace;'>";
    html += "<small style='display:block;margin-top:5px;color:#666;'>Must be exactly 6 digits (000000-999999)</small>";
    html += "</div>";
    html += "<button onclick='updatePassword()' class='btn-primary' style='background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);'>💾 Update Password</button>";
    html += "<button onclick='resetToDefault()' class='btn-delete' style='margin-left:10px;background:#FF9800;animation:none;'>🔄 Reset to Default (123456)</button>";
    html += "</div>";
    html += "</div>";
    html += "<div style='margin-top:30px;padding:15px;background:#e3f2fd;border-left:4px solid #2196F3;border-radius:4px;'>";
    html += "<h4 style='margin-top:0;color:#1976D2;'>💡 Password Requirements</h4>";
    html += "<ul style='margin:10px 0;padding-left:20px;color:#555;'>";
    html += "<li>Must be <strong>exactly 6 digits</strong></li>";
    html += "<li>Valid range: 000000 to 999999</li>";
    html += "<li>Only numeric characters (0-9)</li>";
    html += "<li>No spaces or special characters</li>";
    html += "</ul>";
    html += "<p style='margin:10px 0 0 0;color:#666;font-size:14px;'>";
    html += "✅ Valid: 123456, 000000, 654321<br>";
    html += "❌ Invalid: 12345 (too short), 1234567 (too long), 12345a (contains letter)";
    html += "</p>";
    html += "</div>";
    html += "</div>";

    // Notifications Section
    html += "<div id='notifications-section' class='hidden'>";
    html += "<h3>📢 LoRa Notification Logs</h3>";
    html += "<p class='info'>View notification messages received from nearby LoRa devices. Maximum 20 unique logs are stored.</p>";
    html += "<button onclick='loadNotifications()' class='btn-primary'>🔄 Refresh Logs</button>";
    html += "<button onclick='dismissNotification()' class='btn-delete' style='background:#FF5722;'>✖️ Dismiss Active Notification</button>";
    html += "<div id='notifications-list' style='margin-top:20px;'></div>";
    html += "</div>";

    // Fingerprint Section
    html += "<div id='fingerprint-section' class='hidden'>";
    html += "<h3>👆 Local Fingerprint Database</h3>";
    html += "<p class='info'>Enrolled fingerprints are stored on the R503 sensor. Use the Firebase section to enroll users with fingerprints.</p>";
    html += "<div class='grid'>";
    html += "<button onclick='window.location.href=\"/list\"' class='btn-list'>📋 View All Enrolled Fingerprints</button>";
    html += "<button onclick='deleteAllFingerprints()' class='btn-delete' style='background:#D32F2F;'>⚠️ Delete ALL Fingerprints</button>";
    html += "</div>";
    html += "<h4 style='margin-top:30px;'>Delete Individual Fingerprint</h4>";
    html += "<form method='POST' action='/delete'>";
    html += "<label>Fingerprint ID</label>";
    html += "<input type='number' name='id' min='1' max='127' required placeholder='Enter ID to delete'>";
    html += "<button type='submit' class='btn-delete'>🗑️ Delete Fingerprint</button>";
    html += "</form>";
    html += "</div>";

    // Add User Modal
    html += "<div id='addUserModal' class='modal'>";
    html += "<div class='modal-content'>";
    html += "<span class='close' onclick='closeModal(\"addUserModal\")'>&times;</span>";
    html += "<h2>➕ Add New User</h2>";
    html += "<div class='form-group'>";
    html += "<label>User ID (Student ID)</label>";
    html += "<input type='text' id='newUserId' placeholder='40247907' required>";
    html += "</div>";
    html += "<div class='form-group'>";
    html += "<label>Full Name</label>";
    html += "<input type='text' id='newUserName' placeholder='John Doe' required>";
    html += "</div>";
    html += "<div class='form-group'>";
    html += "<label>Password</label>";
    html += "<input type='password' id='newUserPassword' required>";
    html += "</div>";
    html += "<div class='form-group'>";
    html += "<label>Role</label>";
    html += "<select id='newUserRole'>";
    html += "<option value='student'>Student</option>";
    html += "<option value='admin'>Admin</option>";
    html += "</select>";
    html += "</div>";
    html += "<button onclick='createUser()' class='btn-enroll'>Create User (No Fingerprint)</button>";
    html += "</div>";
    html += "</div>";

    // Edit User Modal
    html += "<div id='editUserModal' class='modal'>";
    html += "<div class='modal-content'>";
    html += "<span class='close' onclick='closeModal(\"editUserModal\")'>&times;</span>";
    html += "<h2>✏️ Edit User</h2>";
    html += "<input type='hidden' id='editUserId'>";
    html += "<div class='form-group'>";
    html += "<label>Full Name</label>";
    html += "<input type='text' id='editUserName' required>";
    html += "</div>";
    html += "<div class='form-group'>";
    html += "<label>Password</label>";
    html += "<input type='password' id='editUserPassword' placeholder='Leave empty to keep current'>";
    html += "</div>";
    html += "<div class='form-group'>";
    html += "<label>Role</label>";
    html += "<select id='editUserRole'>";
    html += "<option value='student'>Student</option>";
    html += "<option value='admin'>Admin</option>";
    html += "</select>";
    html += "</div>";
    html += "<div class='form-group'>";
    html += "<label>Fingerprint ID <span id='editFpStatus' style='font-size:0.9em;color:#666;'></span></label>";
    html += "<input type='number' id='editUserFpId' min='1' max='127' placeholder='Will be set after enrollment' readonly>";
    html += "</div>";
    html += "<button onclick='updateUser()' class='btn-primary'>💾 Save Changes</button>";
    html += "<button onclick='enrollFingerprint()' class='btn-enroll' style='margin-top:10px;'>👆 Enroll Fingerprint Now</button>";
    html += "<button onclick='removeFingerprint()' class='btn-delete' style='margin-top:10px;animation:none;'>🗑️ Remove Fingerprint</button>";
    html += "</div>";
    html += "</div>";

    // Schedule Editor Modal
    html += "<div id='scheduleEditorModal' class='modal'>";
    html += "<div class='modal-content' style='max-width:700px;'>";
    html += "<span class='close' onclick='closeModal(\"scheduleEditorModal\")'>&times;</span>";
    html += "<h2>✏️ Edit Class Schedule</h2>";
    html += "<div class='form-group'>";
    html += "<label>Schedule JSON</label>";
    html += "<textarea id='scheduleJson' rows='15' style='font-family:monospace;font-size:13px;width:100%;padding:10px;border:1px solid #ddd;border-radius:5px;box-sizing:border-box;'></textarea>";
    html += "<small style='color:#666;'>Paste your schedule JSON array here. Use the format reference below.</small>";
    html += "</div>";
    html += "<div id='validation-errors' style='display:none;' class='error'></div>";
    html += "<button onclick='validateAndSaveSchedule()' class='btn-primary' style='background:#4CAF50;'>💾 Validate & Save</button>";
    html += "<button onclick='loadTemplateSchedule()' class='btn-secondary'>📋 Load Example Template</button>";
    html += "</div>";
    html += "</div>";

    html += "<div style='margin-top:30px;'>";
    html += "<a href='/' style='color:#2196F3;text-decoration:none;font-weight:bold;'>← Back to Main Dashboard</a>";
    html += "</div>";

    html += "</div>";

    // JavaScript
    html += "<script>";
    html += "const API_BASE='https://us-central1-smartdoor-system.cloudfunctions.net';";
    html += "const API_KEY='597e7815da0379d9f2bde413697e3c6feac49e054425a53daa1dabff7a0717c2';";
    html += "if(API_KEY==='your-secure-admin-key-here'){";
    html += "console.warn('⚠️ API_KEY not configured! Update in WebPageRenderer.cpp and functions/index.js');";
    html += "}";

    html += "function showSection(section){";
    html += "document.getElementById('firebase-section').className=section==='firebase'?'':'hidden';";
    html += "document.getElementById('schedule-section').className=section==='schedule'?'':'hidden';";
    html += "document.getElementById('password-section').className=section==='password'?'':'hidden';";
    html += "document.getElementById('notifications-section').className=section==='notifications'?'':'hidden';";
    html += "document.getElementById('fingerprint-section').className=section==='fingerprint'?'':'hidden';";
    html += "if(section==='schedule')loadSchedule();";
    html += "if(section==='notifications')loadNotifications();";
    html += "if(section==='password'){document.getElementById('currentPassword').value='••••••';document.getElementById('password-status').innerHTML='';}";
    html += "}";

    html += "function showAddUserModal(){document.getElementById('addUserModal').style.display='block';}";
    html += "function closeModal(id){document.getElementById(id).style.display='none';}";

    // Schedule management functions
    html += "const dayNames=['Sun','Mon','Tue','Wed','Thu','Fri','Sat'];";
    html += "async function loadSchedule(){";
    html += "const scheduleDiv=document.getElementById('current-schedule');";
    html += "scheduleDiv.innerHTML='<div class=\"spinner\"></div>';";
    html += "try{";
    html += "const res=await fetch(API_BASE+'/getSchedule');";
    html += "if(!res.ok)throw new Error('HTTP '+res.status);";
    html += "const data=await res.json();";
    html += "if(!data.schedule||!data.schedule.entries||data.schedule.entries.length===0){";
    html += "scheduleDiv.innerHTML='<p style=\"color:#999;\">No schedule configured yet. Click \"Edit Schedule\" to add classes.</p>';";
    html += "return;";
    html += "}";
    html += "const entries=data.schedule.entries;";
    html += "let html='<div style=\"margin-top:10px;\">';";
    html += "entries.sort((a,b)=>a.dayOfWeek-b.dayOfWeek||a.hour-b.hour||a.minute-b.minute);";
    html += "let currentDay=0;";
    html += "entries.forEach(entry=>{";
    html += "if(entry.dayOfWeek!==currentDay){";
    html += "if(currentDay!==0)html+='</div>';";
    html += "currentDay=entry.dayOfWeek;";
    html += "html+=`<h4 style=\"margin-top:15px;margin-bottom:8px;color:#2196F3;\">${dayNames[entry.dayOfWeek%7]}</h4>`;";
    html += "html+='<div style=\"margin-left:15px;\">';";
    html += "}";
    html += "const endHour=Math.floor((entry.hour*60+entry.minute+entry.duration)/60);";
    html += "const endMin=(entry.hour*60+entry.minute+entry.duration)%60;";
    html += "html+=`<div style=\"padding:8px;margin:5px 0;background:#f9f9f9;border-left:3px solid #f5576c;border-radius:3px;\">`;";
    html += "html+=`<strong>${String(entry.hour).padStart(2,'0')}:${String(entry.minute).padStart(2,'0')} - ${String(endHour).padStart(2,'0')}:${String(endMin).padStart(2,'0')}</strong> `;";
    html += "html+=`(${entry.duration} min)<br>`;";
    html += "html+=`<span style=\"color:#666;\">${entry.courseName}</span><br>`;";
    html += "html+=`<small style=\"color:#999;\">${entry.instructor}</small>`;";
    html += "html+=`</div>`;";
    html += "});";
    html += "if(currentDay!==0)html+='</div>';";
    html += "html+='</div>';";
    html += "const updatedAt=data.schedule.updatedAt?new Date(data.schedule.updatedAt).toLocaleString():'Unknown';";
    html += "html+=`<p style=\"margin-top:15px;color:#999;font-size:0.9em;\">Last updated: ${updatedAt}</p>`;";
    html += "scheduleDiv.innerHTML=html;";
    html += "}catch(e){";
    html += "console.error('Load schedule error:',e);";
    html += "scheduleDiv.innerHTML='<div class=\"error\">Error loading schedule: '+e.message+'</div>';";
    html += "}}";

    html += "async function refreshDeviceSchedule(){";
    html += "const silent=arguments[0]===true;";
    html += "if(!silent&&!confirm('Force the Door Node device to refresh its schedule cache from Firebase immediately?'))return;";
    html += "try{";
    html += "const res=await fetch('/api/refresh-schedule',{method:'POST',credentials:'same-origin'});";
    html += "const data=await res.json();";
    html += "if(res.ok){";
    html += "if(!silent)alert('✓ Device schedule refreshed successfully! The LED status should update within a few seconds.');";
    html += "loadSchedule();";
    html += "}else{";
    html += "if(!silent)alert('❌ Error: '+data.error);";
    html += "}";
    html += "}catch(e){";
    html += "if(!silent)alert('❌ Failed to refresh device schedule: '+e.message);";
    html += "}}";

    html += "function showScheduleEditor(){";
    html += "loadCurrentScheduleToEditor();";
    html += "document.getElementById('scheduleEditorModal').style.display='block';";
    html += "}";

    html += "async function loadCurrentScheduleToEditor(){";
    html += "try{";
    html += "const res=await fetch(API_BASE+'/getSchedule');";
    html += "if(res.ok){";
    html += "const data=await res.json();";
    html += "if(data.schedule&&data.schedule.entries){";
    html += "document.getElementById('scheduleJson').value=JSON.stringify(data.schedule.entries,null,2);";
    html += "}else{";
    html += "document.getElementById('scheduleJson').value='[]';";
    html += "}";
    html += "}else{";
    html += "document.getElementById('scheduleJson').value='[]';";
    html += "}";
    html += "}catch(e){";
    html += "document.getElementById('scheduleJson').value='[]';";
    html += "}}";

    html += "function loadTemplateSchedule(){";
    html += "const template=[";
    html += "{dayOfWeek:1,hour:9,minute:0,duration:90,courseName:'SOEN 422 - Embedded Systems',instructor:'Dr. Smith'},";
    html += "{dayOfWeek:1,hour:14,minute:0,duration:75,courseName:'COMP 445 - Networks',instructor:'Prof. Johnson'},";
    html += "{dayOfWeek:3,hour:10,minute:30,duration:90,courseName:'COMP 353 - Databases',instructor:'Dr. Lee'}";
    html += "];";
    html += "document.getElementById('scheduleJson').value=JSON.stringify(template,null,2);";
    html += "}";

    html += "async function validateAndSaveSchedule(){";
    html += "const errDiv=document.getElementById('validation-errors');";
    html += "errDiv.style.display='none';";
    html += "const jsonText=document.getElementById('scheduleJson').value;";
    html += "let schedule;";
    html += "try{";
    html += "schedule=JSON.parse(jsonText);";
    html += "}catch(e){";
    html += "errDiv.innerHTML='<strong>Invalid JSON:</strong><br>'+e.message;";
    html += "errDiv.style.display='block';";
    html += "return;";
    html += "}";
    html += "if(!Array.isArray(schedule)){";
    html += "errDiv.innerHTML='<strong>Error:</strong> Schedule must be a JSON array';";
    html += "errDiv.style.display='block';";
    html += "return;";
    html += "}";
    html += "try{";
    html += "const res=await fetch(API_BASE+'/updateSchedule',{";
    html += "method:'PUT',";
    html += "headers:{'Content-Type':'application/json','X-Admin-API-Key':API_KEY},";
    html += "body:JSON.stringify({schedule:schedule})";
    html += "});";
    html += "const data=await res.json();";
    html += "if(res.ok){";
    html += "alert('✓ Schedule saved successfully! '+data.entryCount+' entries.');";
    html += "closeModal('scheduleEditorModal');";
    html += "loadSchedule();";
    html += "await refreshDeviceSchedule(true);";
    html += "}else{";
    html += "if(data.validationErrors){";
    html += "errDiv.innerHTML='<strong>Validation Errors:</strong><br>'+data.validationErrors.join('<br>');";
    html += "}else{";
    html += "errDiv.innerHTML='<strong>Error:</strong> '+data.error;";
    html += "}";
    html += "errDiv.style.display='block';";
    html += "}";
    html += "}catch(e){";
    html += "errDiv.innerHTML='<strong>Error:</strong> '+e.message;";
    html += "errDiv.style.display='block';";
    html += "}}";

    html += "async function loadUsers(){";
    html += "const list=document.getElementById('users-list');";
    html += "list.innerHTML='<div class=\"spinner\"></div>';";
    html += "if(API_KEY==='your-secure-admin-key-here'){";
    html += "list.innerHTML='<div class=\"error\"><strong>⚠️ API Key Not Configured</strong><br>'+";
    html += "'Update API_KEY in:<br>1. src/DoorNode/Web/WebPageRenderer.cpp (line ~473)<br>'+";
    html += "'2. door-cloud-function/functions/index.js (line 16)<br><br>'+";
    html += "'Then deploy: <code>firebase deploy --only functions</code></div>';";
    html += "return;";
    html += "}";
    html += "try{";
    html += "const res=await fetch(API_BASE+'/getAllUsers',{headers:{'X-Admin-API-Key':API_KEY}});";
    html += "if(!res.ok){";
    html += "if(res.status===401){";
    html += "list.innerHTML='<p class=\"error\">❌ Unauthorized: API keys don\\'t match!<br>Check ESP32 and Firebase function have same key.</p>';";
    html += "return;";
    html += "}";
    html += "if(res.status===404){";
    html += "list.innerHTML='<p class=\"error\">❌ Function not found!<br>Deploy Firebase functions: <code>firebase deploy --only functions</code></p>';";
    html += "return;";
    html += "}";
    html += "throw new Error('HTTP '+res.status);";
    html += "}";
    html += "const data=await res.json();";
    html += "if(!data.users||Object.keys(data.users).length===0){";
    html += "list.innerHTML='<p class=\"info\">No users found in database.<br>Click \"Add New User\" to create your first user.</p>';return;";
    html += "}";
    html += "let html='';";
    html += "for(const[id,user]of Object.entries(data.users)){";
    html += "const roleClass=user.role==='admin'?'badge-admin':'badge-student';";
    html += "const hasFp=user.fingerprintId?true:false;";
    html += "const fpBadge=hasFp?`<span style=\"background:#4CAF50;color:white;padding:2px 8px;border-radius:10px;font-size:0.8em;margin-left:5px;\">👆 FP: ${user.fingerprintId}</span>`:";
    html += "`<span style=\"background:#F44336;color:white;padding:2px 8px;border-radius:10px;font-size:0.8em;margin-left:5px;\">No FP</span>`;";
    html += "html+=`<div class=\"user-row\">`;";
    html += "html+=`<div class=\"user-info\">`;";
    html += "html+=`<strong>${user.name}</strong> <span class=\"${roleClass}\">${user.role.toUpperCase()}</span>${fpBadge}<br>`;";
    html += "html+=`<small>User ID: ${id}</small>`;";
    html += "html+=`</div>`;";
    html += "html+=`<div class=\"user-actions\">`;";
    html += "html+=`<button onclick='editUser(\"${id}\",${JSON.stringify(user)})' class=\"btn-primary\">Edit</button>`;";
    html += "html+=`<button onclick='deleteUser(\"${id}\")' class=\"btn-delete\">Delete</button>`;";
    html += "html+=`</div></div>`;";
    html += "}";
    html += "list.innerHTML=html;";
    html += "}catch(e){";
    html += "console.error('Load users error:',e);";
    html += "list.innerHTML='<div class=\"error\"><strong>❌ Error loading users</strong><br>'+e.message+'<br><br>'+";
    html += "'<strong>Troubleshooting:</strong><br>'+";
    html += "'1. Check browser console (F12)<br>'+";
    html += "'2. Verify Firebase functions deployed<br>'+";
    html += "'3. Check API keys match<br>'+";
    html += "'4. Check CORS settings</div>';";
    html += "}}";

    html += "async function createUser(){";
    html += "const userId=document.getElementById('newUserId').value;";
    html += "const name=document.getElementById('newUserName').value;";
    html += "const password=document.getElementById('newUserPassword').value;";
    html += "const role=document.getElementById('newUserRole').value;";
    html += "if(!userId||!name||!password){alert('Please fill all required fields');return;}";
    html += "try{";
    html += "const res=await fetch(API_BASE+'/createUser',{";
    html += "method:'POST',";
    html += "headers:{'Content-Type':'application/json','X-Admin-API-Key':API_KEY},";
    html += "body:JSON.stringify({userId,name,password,role,fingerprintId:null})";
    html += "});";
    html += "const data=await res.json();";
    html += "if(res.ok){";
    html += "alert('User created! You can now enroll their fingerprint by editing the user.');";
    html += "closeModal('addUserModal');";
    html += "document.getElementById('newUserId').value='';";
    html += "document.getElementById('newUserName').value='';";
    html += "document.getElementById('newUserPassword').value='';";
    html += "loadUsers();";
    html += "}else{alert('Error: '+data.error);}";
    html += "}catch(e){alert('Error: '+e.message);}}";

    html += "function editUser(id,user){";
    html += "document.getElementById('editUserId').value=id;";
    html += "document.getElementById('editUserName').value=user.name;";
    html += "document.getElementById('editUserPassword').value='';";
    html += "document.getElementById('editUserRole').value=user.role;";
    html += "const fpId=user.fingerprintId;";
    html += "if(fpId){";
    html += "document.getElementById('editUserFpId').value=fpId;";
    html += "document.getElementById('editFpStatus').textContent='(Currently enrolled)';";
    html += "document.getElementById('editFpStatus').style.color='#4CAF50';";
    html += "}else{";
    html += "document.getElementById('editUserFpId').value='';";
    html += "document.getElementById('editFpStatus').textContent='(Not enrolled)';";
    html += "document.getElementById('editFpStatus').style.color='#F44336';";
    html += "}";
    html += "document.getElementById('editUserModal').style.display='block';";
    html += "}";

    html += "async function updateUser(){";
    html += "const userId=document.getElementById('editUserId').value;";
    html += "const name=document.getElementById('editUserName').value;";
    html += "const password=document.getElementById('editUserPassword').value;";
    html += "const role=document.getElementById('editUserRole').value;";
    html += "const fpId=document.getElementById('editUserFpId').value;";
    html += "const body={userId,name,role,fingerprintId:fpId?parseInt(fpId):null};";
    html += "if(password)body.password=password;";
    html += "try{";
    html += "const res=await fetch(API_BASE+'/updateUser',{";
    html += "method:'PUT',";
    html += "headers:{'Content-Type':'application/json','X-Admin-API-Key':API_KEY},";
    html += "body:JSON.stringify(body)";
    html += "});";
    html += "const data=await res.json();";
    html += "if(res.ok){alert('User updated!');closeModal('editUserModal');loadUsers();}";
    html += "else{alert('Error: '+data.error);}";
    html += "}catch(e){alert('Error: '+e.message);}}";

    html += "async function enrollFingerprint(){";
    html += "const userId=document.getElementById('editUserId').value;";
    html += "const userName=document.getElementById('editUserName').value;";
    html += "const currentFpId=document.getElementById('editUserFpId').value;";
    html += "let fpId;";
    html += "if(currentFpId){";
    html += "fpId=parseInt(currentFpId);";
    html += "}else{";
    html += "try{";
    html += "const res=await fetch('/next-fp-id');";
    html += "if(res.ok){";
    html += "const data=await res.json();";
    html += "fpId=data.nextId;";
    html += "}else{";
    html += "alert('Error getting next available ID. Using ID 1 as fallback.');";
    html += "fpId=1;";
    html += "}";
    html += "}catch(e){";
    html += "alert('Error: '+e.message+'. Using ID 1 as fallback.');";
    html += "fpId=1;";
    html += "}";
    html += "}";
    html += "showEnrollmentGuide(fpId,userName);";
    html += "}";

    html += "function showEnrollmentGuide(fpId,userName){";
    html += "document.getElementById('editUserModal').style.display='none';";
    html += "const modal=document.createElement('div');";
    html += "modal.className='modal';";
    html += "modal.id='enrollmentGuideModal';";
    html += "modal.style.display='block';";
    html += "let modalHtml='';";
    html += "modalHtml+='<div class=\"modal-content\" style=\"max-width:600px;\">';";
    html += "modalHtml+='<h2 style=\"margin-top:0;color:#2196F3;\">👆 Fingerprint Enrollment</h2>';";
    html += "modalHtml+='<div style=\"background:#E3F2FD;padding:15px;border-radius:8px;margin-bottom:20px;\">';";
    html += "modalHtml+='<p style=\"margin:0;\"><strong>User:</strong> '+userName+'</p>';";
    html += "modalHtml+='<p style=\"margin:5px 0 0 0;\"><strong>Fingerprint ID:</strong> #'+fpId+'</p>';";
    html += "modalHtml+='</div>';";
    html += "modalHtml+='<h3 style=\"margin-top:20px;margin-bottom:10px;color:#666;\">Follow these steps (watch the LED):</h3>';";
    html += "modalHtml+='<div id=\"enrollment-status\" style=\"padding:10px;margin-bottom:15px;background:#E3F2FD;border-radius:5px;text-align:center;font-weight:bold;color:#1976D2;display:none;\">⏳ Watch the LED on the device for instructions...</div>';";
    html += "modalHtml+='<div id=\"step-1\" class=\"enroll-step\" style=\"padding:12px;margin:8px 0;border-left:4px solid #2196F3;background:#fafafa;border-radius:5px;opacity:0.5;transition:all 0.3s;\">';";
    html += "modalHtml+='<div style=\"display:flex;align-items:center;gap:12px;\">';";
    html += "modalHtml+='<div style=\"width:36px;height:36px;border-radius:50%;background:#2196F3;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;\">1</div>';";
    html += "modalHtml+='<div style=\"flex:1;\"><strong style=\"font-size:16px;\">Place your finger</strong><br><small style=\"color:#2196F3;\">LED: 🔵 Blue Breathing</small></div>';";
    html += "modalHtml+='</div></div>';";
    html += "modalHtml+='<div id=\"step-2\" class=\"enroll-step\" style=\"padding:12px;margin:8px 0;border-left:4px solid #F44336;background:#fafafa;border-radius:5px;opacity:0.5;transition:all 0.3s;\">';";
    html += "modalHtml+='<div style=\"display:flex;align-items:center;gap:12px;\">';";
    html += "modalHtml+='<div style=\"width:36px;height:36px;border-radius:50%;background:#F44336;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;\">2</div>';";
    html += "modalHtml+='<div style=\"flex:1;\"><strong style=\"font-size:16px;\">Remove your finger</strong><br><small style=\"color:#F44336;\">LED: 🔴 Red Solid</small></div>';";
    html += "modalHtml+='</div></div>';";
    html += "modalHtml+='<div id=\"step-3\" class=\"enroll-step\" style=\"padding:12px;margin:8px 0;border-left:4px solid #9C27B0;background:#fafafa;border-radius:5px;opacity:0.5;transition:all 0.3s;\">';";
    html += "modalHtml+='<div style=\"display:flex;align-items:center;gap:12px;\">';";
    html += "modalHtml+='<div style=\"width:36px;height:36px;border-radius:50%;background:#9C27B0;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;\">3</div>';";
    html += "modalHtml+='<div style=\"flex:1;\"><strong style=\"font-size:16px;\">Place SAME finger again</strong><br><small style=\"color:#9C27B0;\">LED: 🟣 Purple Breathing</small></div>';";
    html += "modalHtml+='</div></div>';";
    html += "modalHtml+='<div id=\"step-4\" class=\"enroll-step\" style=\"padding:12px;margin:8px 0;border-left:4px solid #4CAF50;background:#fafafa;border-radius:5px;opacity:0.5;transition:all 0.3s;\">';";
    html += "modalHtml+='<div style=\"display:flex;align-items:center;gap:12px;\">';";
    html += "modalHtml+='<div style=\"width:36px;height:36px;border-radius:50%;background:#4CAF50;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;\">4</div>';";
    html += "modalHtml+='<div style=\"flex:1;\"><strong style=\"font-size:16px;\">Processing...</strong><br><small style=\"color:#2196F3;\">LED: 🔵 Blue Flashing</small></div>';";
    html += "modalHtml+='</div></div>';";
    html += "modalHtml+='<button id=\"start-enroll-btn\" onclick=\\'startEnrollment('+fpId+',\"'+userName+'\")\\'  class=\"btn-enroll\" style=\"width:100%;margin-top:20px;\">▶ Start Enrollment</button>';";
    html += "modalHtml+='<button onclick=\"cancelEnrollment()\" class=\"btn-secondary\" style=\"width:100%;margin-top:10px;\">✕ Cancel</button>';";
    html += "modalHtml+='</div>';";
    html += "modal.innerHTML=modalHtml;";
    html += "document.body.appendChild(modal);";
    html += "}";

    html += "function cancelEnrollment(){";
    html += "document.getElementById('enrollmentGuideModal').remove();";
    html += "document.getElementById('editUserModal').style.display='block';";
    html += "}";

    html += "async function startEnrollment(fpId,userName){";
    html += "const btn=document.getElementById('start-enroll-btn');";
    html += "const statusDiv=document.getElementById('enrollment-status');";
    html += "btn.disabled=true;";
    html += "btn.textContent='⏳ Enrolling - Follow the LED on the device...';";
    html += "statusDiv.style.display='block';";
    html += "const step1=document.getElementById('step-1');";
    html += "const step2=document.getElementById('step-2');";
    html += "const step3=document.getElementById('step-3');";
    html += "const step4=document.getElementById('step-4');";
    html += "setTimeout(()=>{step1.style.opacity='1';step1.style.background='white';step1.style.boxShadow='0 4px 8px rgba(33,150,243,0.3)';},200);";
    html += "setTimeout(()=>{step1.style.opacity='0.7';step1.style.boxShadow='0 2px 4px rgba(0,0,0,0.1)';step2.style.opacity='1';step2.style.background='white';step2.style.boxShadow='0 4px 8px rgba(244,67,54,0.3)';},2500);";
    html += "setTimeout(()=>{step2.style.opacity='0.7';step2.style.boxShadow='0 2px 4px rgba(0,0,0,0.1)';step3.style.opacity='1';step3.style.background='white';step3.style.boxShadow='0 4px 8px rgba(156,39,176,0.3)';},4500);";
    html += "setTimeout(()=>{step3.style.opacity='0.7';step3.style.boxShadow='0 2px 4px rgba(0,0,0,0.1)';step4.style.opacity='1';step4.style.background='white';step4.style.boxShadow='0 4px 8px rgba(76,175,80,0.3)';},7000);";
    html += "const form=new FormData();";
    html += "form.append('id',fpId);";
    html += "form.append('username',userName);";
    html += "try{";
    html += "const res=await fetch('/enroll',{method:'POST',body:form});";
    html += "if(res.ok){";
    html += "document.getElementById('enrollmentGuideModal').remove();";
    html += "document.getElementById('editUserFpId').value=fpId;";
    html += "document.getElementById('editFpStatus').textContent='(Syncing to Firebase...)';";
    html += "document.getElementById('editFpStatus').style.color='#FF9800';";
    html += "document.getElementById('editUserModal').style.display='block';";
    html += "const userId=document.getElementById('editUserId').value;";
    html += "const name=document.getElementById('editUserName').value;";
    html += "const password=document.getElementById('editUserPassword').value;";
    html += "const role=document.getElementById('editUserRole').value;";
    html += "const body={userId,name,role,fingerprintId:parseInt(fpId)};";
    html += "if(password)body.password=password;";
    html += "const updateRes=await fetch(API_BASE+'/updateUser',{";
    html += "method:'PUT',";
    html += "headers:{'Content-Type':'application/json','X-Admin-API-Key':API_KEY},";
    html += "body:JSON.stringify(body)";
    html += "});";
    html += "if(updateRes.ok){";
    html += "document.getElementById('editFpStatus').textContent='(Enrolled)';";
    html += "document.getElementById('editFpStatus').style.color='#4CAF50';";
    html += "alert('✓ Fingerprint enrolled and synced to Firebase!');";
    html += "closeModal('editUserModal');";
    html += "loadUsers();";
    html += "}else{";
    html += "document.getElementById('editFpStatus').textContent='(Enrolled but sync failed)';";
    html += "document.getElementById('editFpStatus').style.color='#F44336';";
    html += "alert('⚠️ Fingerprint enrolled on sensor but Firebase sync failed. Click Save Changes to retry.');";
    html += "}";
    html += "}else{";
    html += "alert('Enrollment failed: HTTP '+res.status);";
    html += "document.getElementById('enrollmentGuideModal').remove();";
    html += "document.getElementById('editUserModal').style.display='block';";
    html += "}";
    html += "}catch(e){";
    html += "alert('Error: '+e.message);";
    html += "document.getElementById('enrollmentGuideModal').remove();";
    html += "document.getElementById('editUserModal').style.display='block';";
    html += "}}";

    html += "async function removeFingerprint(){";
    html += "const fpId=document.getElementById('editUserFpId').value;";
    html += "if(!fpId){alert('No fingerprint enrolled for this user');return;}";
    html += "if(!confirm('Remove fingerprint ID '+fpId+' from both the sensor and this user?'))return;";
    html += "try{";
    html += "const fpRes=await fetch('/delete?id='+fpId,{method:'POST'});";
    html += "if(fpRes.ok){";
    html += "document.getElementById('editUserFpId').value='';";
    html += "document.getElementById('editFpStatus').textContent='(Not enrolled)';";
    html += "document.getElementById('editFpStatus').style.color='#F44336';";
    html += "await updateUser();";
    html += "alert('Fingerprint removed successfully!');";
    html += "}else{";
    html += "alert('Failed to remove fingerprint from sensor');";
    html += "}";
    html += "}catch(e){alert('Error: '+e.message);}}";

    html += "async function deleteUser(id){";
    html += "if(!confirm('Delete user '+id+'? This will also remove their fingerprint from the sensor.'))return;";
    html += "try{";
    html += "const getUserRes=await fetch(API_BASE+'/getAllUsers',{headers:{'X-Admin-API-Key':API_KEY}});";
    html += "if(getUserRes.ok){";
    html += "const userData=await getUserRes.json();";
    html += "const user=userData.users[id];";
    html += "if(user&&user.fingerprintId){";
    html += "const fpRes=await fetch('/delete?id='+user.fingerprintId,{method:'POST'});";
    html += "if(!fpRes.ok)console.warn('Failed to delete fingerprint ID',user.fingerprintId);";
    html += "}";
    html += "}";
    html += "const res=await fetch(API_BASE+'/deleteUser?userId='+id,{";
    html += "method:'DELETE',";
    html += "headers:{'X-Admin-API-Key':API_KEY}";
    html += "});";
    html += "if(res.ok){alert('User and fingerprint deleted!');loadUsers();}";
    html += "else{alert('Error deleting user');}";
    html += "}catch(e){alert('Error: '+e.message);}}";

    html += "async function deleteAllFingerprints(){";
    html += "try{";
    html += "const getUserRes=await fetch(API_BASE+'/getAllUsers',{headers:{'X-Admin-API-Key':API_KEY}});";
    html += "if(!getUserRes.ok){alert('Error fetching users from Firebase');return;}";
    html += "const userData=await getUserRes.json();";
    html += "let usersWithFingerprints=0;";
    html += "if(userData.users){";
    html += "Object.values(userData.users).forEach(user=>{";
    html += "if(user.fingerprintId)usersWithFingerprints++;";
    html += "});";
    html += "}";
    html += "const msg=`Delete ALL fingerprints from sensor AND clear fingerprint associations for ${usersWithFingerprints} user(s) in Firebase?\\n\\nThis cannot be undone!`;";
    html += "if(!confirm(msg))return;";
    html += "const sensorRes=await fetch('/delete-all',{method:'POST'});";
    html += "if(!sensorRes.ok){alert('Error deleting fingerprints from sensor');return;}";
    html += "if(userData.users){";
    html += "for(const userId in userData.users){";
    html += "const user=userData.users[userId];";
    html += "if(user.fingerprintId){";
    html += "const updateRes=await fetch(API_BASE+'/updateUser',{";
    html += "method:'PUT',";
    html += "headers:{'Content-Type':'application/json','X-Admin-API-Key':API_KEY},";
    html += "body:JSON.stringify({userId:userId,fingerprintId:null})";
    html += "});";
    html += "if(!updateRes.ok)console.warn('Failed to clear fingerprint for user',userId);";
    html += "}";
    html += "}";
    html += "}";
    html += "alert('✓ All fingerprints deleted from sensor and Firebase!');";
    html += "loadUsers();";
    html += "}catch(e){alert('Error: '+e.message);}}";

    // Notification functions
    html += "async function loadNotifications(){";
    html += "const notifList=document.getElementById('notifications-list');";
    html += "notifList.innerHTML='<div class=\"spinner\"></div>';";
    html += "try{";
    html += "const res=await fetch('/notifications');";
    html += "if(!res.ok)throw new Error('HTTP '+res.status);";
    html += "const data=await res.json();";
    html += "if(!data.logs||data.logs.length===0){";
    html += "notifList.innerHTML='<p style=\"color:#999;text-align:center;padding:20px;\">No notification logs yet</p>';";
    html += "return;";
    html += "}";
    html += "let html='<div style=\"margin-top:10px;\">';";
    html += "data.logs.forEach((log,idx)=>{";
    html += "const typeColor=log.type===0?'#FFA726':'#F44336';";
    html += "const typeName=log.type===0?'WARNING':'ALERT';";
    html += "const activeTag=log.active?'<span style=\"background:#4CAF50;color:white;padding:3px 8px;border-radius:3px;font-size:0.8em;margin-left:10px;\">ACTIVE</span>':'';";
    html += "const timeStr=new Date(log.timestamp*1000).toLocaleString();";
    html += "html+=`<div style=\"padding:15px;margin:10px 0;background:${log.active?'#FFF3E0':'#f9f9f9'};border-left:4px solid ${typeColor};border-radius:5px;box-shadow:0 2px 4px rgba(0,0,0,0.1);\">`;";
    html += "html+=`<div style=\"display:flex;align-items:center;justify-content:space-between;margin-bottom:5px;\">`;";
    html += "html+=`<strong style=\"color:${typeColor};\">${typeName}</strong>${activeTag}`;";
    html += "html+=`</div>`;";
    html += "html+=`<div style=\"color:#333;margin:8px 0;font-size:1.05em;\">${log.message}</div>`;";
    html += "html+=`<div style=\"color:#999;font-size:0.85em;\">${timeStr}</div>`;";
    html += "html+=`</div>`;";
    html += "});";
    html += "html+='</div>';";
    html += "notifList.innerHTML=html;";
    html += "}catch(e){";
    html += "console.error('Load notifications error:',e);";
    html += "notifList.innerHTML='<div class=\"error\">Error loading notifications: '+e.message+'</div>';";
    html += "}}";

    html += "async function dismissNotification(){";
    html += "if(!confirm('Dismiss the active notification?'))return;";
    html += "try{";
    html += "const res=await fetch('/dismiss-notification',{method:'POST'});";
    html += "if(res.ok){";
    html += "alert('✓ Notification dismissed');";
    html += "loadNotifications();";
    html += "}else{";
    html += "alert('Error dismissing notification');";
    html += "}";
    html += "}catch(e){alert('Error: '+e.message);}}";

    // Password management functions
    html += "let passwordRevealed=false;";
    html += "async function loadPassword(){";
    html += "const statusDiv=document.getElementById('password-status');";
    html += "const pwdInput=document.getElementById('currentPassword');";
    html += "statusDiv.innerHTML='<div class=\"spinner\" style=\"display:inline-block;width:16px;height:16px;margin-right:5px;\"></div> Loading...';";
    html += "try{";
    html += "const res=await fetch('/api/password');";
    html += "if(!res.ok){";
    html += "if(res.status===403){";
    html += "throw new Error('Access denied. Admin privileges required.');";
    html += "}";
    html += "throw new Error('HTTP '+res.status);";
    html += "}";
    html += "const data=await res.json();";
    html += "pwdInput.value=data.password;";
    html += "pwdInput.type='text';";
    html += "passwordRevealed=true;";
    html += "const statusText=data.isDefault?'<span style=\"color:#FF9800;\">⚠️ Using default password</span>':'<span style=\"color:#4CAF50;\">✓ Custom password set</span>';";
    html += "statusDiv.innerHTML=statusText;";
    html += "}catch(e){";
    html += "statusDiv.innerHTML='<span style=\"color:#F44336;\">✗ Error: '+e.message+'</span>';";
    html += "console.error('Load password error:',e);";
    html += "}}";

    html += "function togglePasswordVisibility(){";
    html += "const pwdInput=document.getElementById('currentPassword');";
    html += "if(passwordRevealed){";
    html += "pwdInput.type=pwdInput.type==='password'?'text':'password';";
    html += "}else{";
    html += "loadPassword();";
    html += "}}";

    html += "async function updatePassword(){";
    html += "const newPwd=document.getElementById('newPassword').value.trim();";
    html += "const statusDiv=document.getElementById('password-status');";
    html += "if(!/^[0-9]{6}$/.test(newPwd)){";
    html += "statusDiv.innerHTML='<span style=\"color:#F44336;\">✗ Invalid format. Must be exactly 6 digits.</span>';";
    html += "return;";
    html += "}";
    html += "if(!confirm('Update door password to: '+newPwd+'?'))return;";
    html += "statusDiv.innerHTML='<div class=\"spinner\" style=\"display:inline-block;width:16px;height:16px;margin-right:5px;\"></div> Updating...';";
    html += "try{";
    html += "const res=await fetch('/api/password',{";
    html += "method:'POST',";
    html += "headers:{'Content-Type':'application/x-www-form-urlencoded'},";
    html += "body:'password='+encodeURIComponent(newPwd)";
    html += "});";
    html += "if(!res.ok){";
    html += "const data=await res.json();";
    html += "throw new Error(data.error||'HTTP '+res.status);";
    html += "}";
    html += "const data=await res.json();";
    html += "statusDiv.innerHTML='<span style=\"color:#4CAF50;\">✓ '+data.message+'</span>';";
    html += "document.getElementById('newPassword').value='';";
    html += "document.getElementById('currentPassword').value=newPwd;";
    html += "document.getElementById('currentPassword').type='text';";
    html += "passwordRevealed=true;";
    html += "alert('✓ Password updated successfully!');";
    html += "}catch(e){";
    html += "statusDiv.innerHTML='<span style=\"color:#F44336;\">✗ Error: '+e.message+'</span>';";
    html += "console.error('Update password error:',e);";
    html += "}}";

    html += "async function resetToDefault(){";
    html += "if(!confirm('Reset door password to default (123456)?'))return;";
    html += "document.getElementById('newPassword').value='123456';";
    html += "await updatePassword();";
    html += "}";

    html += "window.onclick=function(e){";
    html += "if(e.target.className==='modal'){e.target.style.display='none';}";
    html += "}";
    html += "</script>";

    html += getHTMLFooter();
    return html;
}
