/**
 * secrets.example.h
 *
 * Copy this file to include/secrets.h and fill in your own keys.
 * include/secrets.h is git-ignored, so real keys never get committed.
 */

#ifndef SECRETS_H
#define SECRETS_H

// TTN (The Things Network) LoRaWAN AppKey, 16 bytes, from your TTN device page
#define TTN_APP_KEY 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00

// Admin API key for the Firebase Cloud Functions (must match ADMIN_API_KEY in
// door-cloud-function/functions/.env)
#define ADMIN_API_KEY "your-secure-admin-key-here"

#endif // SECRETS_H
