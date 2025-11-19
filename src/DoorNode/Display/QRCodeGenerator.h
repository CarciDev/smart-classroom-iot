/**
 * QRCodeGenerator.h
 *
 * QR code generation for web access
 */

#ifndef QRCODE_GENERATOR_H
#define QRCODE_GENERATOR_H

#include <Arduino.h>
#include "Adafruit_ThinkInk.h"
#include "qrcode.h"

class QRCodeGenerator
{
public:
    // Draw QR code on display at specified position
    static void drawQRCode(ThinkInk_270_Tricolor_Z70 *display,
                           int16_t x,
                           int16_t y,
                           const char *url);

    // Get QR code size in pixels for layout calculation
    static int getQRCodeSize(const char *url);

private:
    static const int MODULE_SIZE = 2; // 2x2 pixels per QR module
};

#endif // QRCODE_GENERATOR_H
