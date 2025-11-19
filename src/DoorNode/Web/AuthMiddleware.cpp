/**
 * AuthMiddleware.cpp
 *
 * Implementation of web authentication
 */

#include "AuthMiddleware.h"

AuthMiddleware::AuthMiddleware()
    : adminLoggedIn(false)
{
}

bool AuthMiddleware::checkAuthentication(WebServer *server)
{
    // Check for session cookie
    if (server->hasHeader("Cookie"))
    {
        String cookie = server->header("Cookie");
        Serial.printf("[Auth] Cookie header: %s\n", cookie.c_str());
        Serial.printf("[Auth] Expected token: %s\n", sessionToken.c_str());
        if (cookie.indexOf("session=" + sessionToken) >= 0 && sessionToken.length() > 0)
        {
            Serial.println("[Auth] ✓ Authentication successful");
            return true;
        }
    }
    else
    {
        Serial.println("[Auth] No Cookie header found");
    }
    return false;
}

bool AuthMiddleware::isAdmin(WebServer *server)
{
    return checkAuthentication(server) && adminLoggedIn;
}

void AuthMiddleware::setAuthCookie(WebServer *server, bool isAdmin)
{
    sessionToken = generateToken();
    adminLoggedIn = isAdmin;

    String cookieValue = "session=" + sessionToken + "; Path=/; Max-Age=3600; SameSite=Lax";
    Serial.printf("[Auth] Setting cookie: %s\n", cookieValue.c_str());
    Serial.printf("[Auth] Admin: %s\n", isAdmin ? "true" : "false");

    server->sendHeader("Set-Cookie", cookieValue);
}

void AuthMiddleware::clearAuth(WebServer *server)
{
    sessionToken = "";
    adminLoggedIn = false;
    server->sendHeader("Set-Cookie", "session=; Path=/; Max-Age=0");
}

String AuthMiddleware::generateToken()
{
    // Simple token generation (use proper crypto in production)
    return String(random(100000, 999999)) + String(millis());
}
