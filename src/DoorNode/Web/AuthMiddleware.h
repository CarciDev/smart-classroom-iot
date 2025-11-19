/**
 * AuthMiddleware.h
 *
 * Web authentication and session management
 */

#ifndef AUTH_MIDDLEWARE_H
#define AUTH_MIDDLEWARE_H

#include <Arduino.h>
#include <WebServer.h>

// Credentials
#define ADMIN_USERNAME "admin"
#define ADMIN_PASSWORD "admin"
#define STUDENT_USERNAME "student"
#define STUDENT_PASSWORD "student"

class AuthMiddleware
{
public:
    AuthMiddleware();

    // Check if request has valid authentication
    bool checkAuthentication(WebServer *server);

    // Check if user has admin privileges
    bool isAdmin(WebServer *server);

    // Set authentication cookie
    void setAuthCookie(WebServer *server, bool isAdmin);

    // Clear authentication
    void clearAuth(WebServer *server);

private:
    // Simple session token (in production, use proper session management)
    String sessionToken;
    bool adminLoggedIn;

    // Generate session token
    String generateToken();
};

#endif // AUTH_MIDDLEWARE_H
