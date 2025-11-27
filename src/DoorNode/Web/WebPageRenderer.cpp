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
           ".enroll-step{transition:all 0.5s ease;}"
           ".enroll-step.active{animation:fadeIn 0.5s ease;}"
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
           "background:rgba(0,0,0,0.5);}"
           ".modal-content{background:#fff;margin:5% auto;padding:30px;border-radius:10px;width:90%;max-width:500px;"
           "box-shadow:0 4px 20px rgba(0,0,0,0.3);}"
           ".close{color:#aaa;float:right;font-size:28px;font-weight:bold;cursor:pointer;}"
           ".close:hover{color:#000;}"
           "table{width:100%;border-collapse:collapse;margin:20px 0;}"
           "th{background:#2196F3;color:white;padding:12px;text-align:left;}"
           "td{padding:12px;border-bottom:1px solid #ddd;}"
           "tr:hover{background:#f5f5f5;}"
           ".hidden{display:none;}"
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

    html += "<div style='display:flex;gap:10px;margin:20px 0;'>";
    html += "<button onclick='showSection(\"firebase\")' class='btn-primary' style='flex:1;'>Firebase Users</button>";
    html += "<button onclick='showSection(\"fingerprint\")' class='btn-enroll' style='flex:1;'>Fingerprint Local DB</button>";
    html += "</div>";

    // Firebase Section
    html += "<div id='firebase-section'>";
    html += "<h3>🔥 Firebase User Database</h3>";
    html += "<button onclick='loadUsers()' class='btn-primary'>🔄 Load All Users</button>";
    html += "<button onclick='showAddUserModal()' class='btn-enroll'>➕ Add New User</button>";
    html += "<div id='users-list' style='margin-top:20px;'></div>";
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
    html += "document.getElementById('fingerprint-section').className=section==='fingerprint'?'':'hidden';";
    html += "}";

    html += "function showAddUserModal(){document.getElementById('addUserModal').style.display='block';}";
    html += "function closeModal(id){document.getElementById(id).style.display='none';}";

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
    html += "modal.innerHTML=`<div class='modal-content' style='max-width:600px;'>`;";
    html += "modal.innerHTML+=`<h2 style='margin-top:0;color:#2196F3;'>👆 Fingerprint Enrollment</h2>`;";
    html += "modal.innerHTML+=`<div style='background:#E3F2FD;padding:15px;border-radius:8px;margin-bottom:20px;'>`;";
    html += "modal.innerHTML+=`<p style='margin:0;'><strong>User:</strong> ${userName}</p>`;";
    html += "modal.innerHTML+=`<p style='margin:5px 0 0 0;'><strong>Fingerprint ID:</strong> #${fpId}</p>`;";
    html += "modal.innerHTML+=`</div>`;";
    html += "modal.innerHTML+=`<h3 style='margin-top:20px;margin-bottom:10px;color:#666;'>Follow these steps:</h3>`;";
    html += "modal.innerHTML+=`<div id='step-1' class='enroll-step' style='padding:12px;margin:8px 0;border-left:4px solid #2196F3;background:white;border-radius:5px;box-shadow:0 2px 4px rgba(0,0,0,0.1);'>`;";
    html += "modal.innerHTML+=`<div style='display:flex;align-items:center;gap:12px;'>`;";
    html += "modal.innerHTML+=`<div style='width:36px;height:36px;border-radius:50%;background:#2196F3;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;'>1</div>`;";
    html += "modal.innerHTML+=`<div style='flex:1;'><strong style='font-size:16px;'>Place your finger</strong><br><small style='color:#2196F3;'>LED: 🔵 Blue Breathing</small></div>`;";
    html += "modal.innerHTML+=`</div></div>`;";
    html += "modal.innerHTML+=`<div id='step-2' class='enroll-step' style='padding:12px;margin:8px 0;border-left:4px solid #F44336;background:#fafafa;border-radius:5px;opacity:0.4;'>`;";
    html += "modal.innerHTML+=`<div style='display:flex;align-items:center;gap:12px;'>`;";
    html += "modal.innerHTML+=`<div style='width:36px;height:36px;border-radius:50%;background:#F44336;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;'>2</div>`;";
    html += "modal.innerHTML+=`<div style='flex:1;'><strong style='font-size:16px;'>Remove your finger</strong><br><small style='color:#F44336;'>LED: 🔴 Red Solid</small></div>`;";
    html += "modal.innerHTML+=`</div></div>`;";
    html += "modal.innerHTML+=`<div id='step-3' class='enroll-step' style='padding:12px;margin:8px 0;border-left:4px solid #9C27B0;background:#fafafa;border-radius:5px;opacity:0.4;'>`;";
    html += "modal.innerHTML+=`<div style='display:flex;align-items:center;gap:12px;'>`;";
    html += "modal.innerHTML+=`<div style='width:36px;height:36px;border-radius:50%;background:#9C27B0;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;'>3</div>`;";
    html += "modal.innerHTML+=`<div style='flex:1;'><strong style='font-size:16px;'>Place SAME finger again</strong><br><small style='color:#9C27B0;'>LED: 🟣 Purple Breathing</small></div>`;";
    html += "modal.innerHTML+=`</div></div>`;";
    html += "modal.innerHTML+=`<div id='step-4' class='enroll-step' style='padding:12px;margin:8px 0;border-left:4px solid #4CAF50;background:#fafafa;border-radius:5px;opacity:0.4;'>`;";
    html += "modal.innerHTML+=`<div style='display:flex;align-items:center;gap:12px;'>`;";
    html += "modal.innerHTML+=`<div style='width:36px;height:36px;border-radius:50%;background:#4CAF50;display:flex;align-items:center;justify-content:center;color:white;font-weight:bold;flex-shrink:0;font-size:18px;'>4</div>`;";
    html += "modal.innerHTML+=`<div style='flex:1;'><strong style='font-size:16px;'>Processing...</strong><br><small style='color:#2196F3;'>LED: 🔵 Blue Flashing</small></div>`;";
    html += "modal.innerHTML+=`</div></div>`;";
    html += "modal.innerHTML+=`<button id='start-enroll-btn' onclick='startEnrollment(${fpId},\"${userName}\")' class='btn-enroll' style='width:100%;margin-top:20px;'>▶ Start Enrollment</button>`;";
    html += "modal.innerHTML+=`<button onclick='cancelEnrollment()' class='btn-secondary' style='width:100%;margin-top:10px;'>✕ Cancel</button>`;";
    html += "modal.innerHTML+=`</div>`;";
    html += "document.body.appendChild(modal);";
    html += "}";

    html += "function cancelEnrollment(){";
    html += "document.getElementById('enrollmentGuideModal').remove();";
    html += "document.getElementById('editUserModal').style.display='block';";
    html += "}";

    html += "async function startEnrollment(fpId,userName){";
    html += "document.getElementById('start-enroll-btn').disabled=true;";
    html += "document.getElementById('start-enroll-btn').textContent='⏳ Enrolling...';";
    html += "const form=new FormData();";
    html += "form.append('id',fpId);";
    html += "form.append('username',userName);";
    html += "try{";
    html += "const res=await fetch('/enroll',{method:'POST',body:form});";
    html += "if(res.ok){";
    html += "setTimeout(()=>{document.getElementById('step-1').style.opacity='1';document.getElementById('step-1').style.background='white';},500);";
    html += "setTimeout(()=>{document.getElementById('step-2').style.opacity='1';document.getElementById('step-2').style.background='white';},8000);";
    html += "setTimeout(()=>{document.getElementById('step-3').style.opacity='1';document.getElementById('step-3').style.background='white';},12000);";
    html += "setTimeout(()=>{document.getElementById('step-4').style.opacity='1';document.getElementById('step-4').style.background='white';},20000);";
    html += "setTimeout(async ()=>{";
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
    html += "},25000);";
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

    html += "window.onclick=function(e){";
    html += "if(e.target.className==='modal'){e.target.style.display='none';}";
    html += "};";
    html += "</script>";

    html += getHTMLFooter();
    return html;
}
