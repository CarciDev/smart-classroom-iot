/**
 * QRCodeGenerator.cpp
 *
 * Implementation of QR code generation
 */

#include "QRCodeGenerator.h"

const int QRCodeGenerator::MODULE_SIZE;

void QRCodeGenerator::drawQRCode(ThinkInk_270_Tricolor_Z70 *display,
                                 int16_t x,
                                 int16_t y,
                                 const char *url)
{
    QRCode qrcode;

    // Allocate buffer for QR code data (Version 3 = up to 84 alphanumeric chars)
    uint8_t qrcodeData[qrcode_getBufferSize(3)];

    // Generate QR code
    qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, url);

    int qrSize = qrcode.size * MODULE_SIZE;

    // Draw white background
    display->fillRect(x - 2, y - 2, qrSize + 4, qrSize + 4, EPD_WHITE);

    // Draw RED border for visibility
    display->drawRect(x - 2, y - 2, qrSize + 4, qrSize + 4, EPD_RED);

    // Render QR code modules in BLACK
    for (uint8_t row = 0; row < qrcode.size; row++)
    {
        for (uint8_t col = 0; col < qrcode.size; col++)
        {
            if (qrcode_getModule(&qrcode, col, row))
            {
                // Draw filled square for black module
                int px = x + col * MODULE_SIZE;
                int py = y + row * MODULE_SIZE;
                display->fillRect(px, py, MODULE_SIZE, MODULE_SIZE, EPD_BLACK);
            }
        }
    }

    Serial.printf("  ✓ QR Code: %dx%d modules (%dx%d pixels)\n",
                  qrcode.size, qrcode.size, qrSize, qrSize);
}

int QRCodeGenerator::getQRCodeSize(const char *url)
{
    QRCode qrcode;
    uint8_t qrcodeData[qrcode_getBufferSize(3)];
    qrcode_initText(&qrcode, qrcodeData, 3, ECC_LOW, url);
    return qrcode.size * MODULE_SIZE;
}
