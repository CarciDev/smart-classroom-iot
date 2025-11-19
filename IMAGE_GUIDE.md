# How to Load Images on E-Ink Display

## Quick Method (Online Converter)

### Step 1: Prepare Your Image
1. Resize image to fit display (264x176 pixels or smaller)
2. Use PNG, JPG, or BMP format

### Step 2: Convert to C Array
Use this online tool: **https://javl.github.io/image2cpp/**

Settings:
- **Canvas size:** Set to your image dimensions
- **Background color:** White (for e-ink)
- **Invert colors:** Check if needed
- **Brightness/Contrast:** Adjust for better results
- **Output:** Arduino code, single bitmap

### Step 3: Copy the Generated Code
You'll get something like:
```cpp
const unsigned char myImage [] PROGMEM = {
  0xff, 0xff, 0xff, 0xff, 0xff, 0xff, ...
};
```

### Step 4: Add to Your Code

```cpp
#include "Adafruit_ThinkInk.h"

// Paste the bitmap array here
const unsigned char myImage[] PROGMEM = {
  0xff, 0xff, 0xff, 0xff, // ... your bitmap data
};

// Display setup code...
ThinkInk_270_Tricolor_Z70 display(...);

void setup() {
  display.begin(THINKINK_TRICOLOR);
  display.clearBuffer();
  
  // Draw the bitmap
  // drawBitmap(x, y, bitmap, width, height, color)
  display.drawBitmap(0, 0, myImage, 100, 50, EPD_BLACK);
  
  display.display();
}
```

## Method 2: Load from SD Card (Advanced)

If your display has SD card support, you can load images dynamically:

### Requirements:
```ini
lib_deps = 
  adafruit/Adafruit GFX Library
  adafruit/Adafruit EPD
  adafruit/Adafruit BusIO
  adafruit/Adafruit ImageReader Library
```

### Code Example:
```cpp
#include "Adafruit_ThinkInk.h"
#include "Adafruit_ImageReader.h"
#include "SdFat.h"

SdFat SD;
Adafruit_ImageReader reader(SD);
ThinkInk_270_Tricolor_Z70 display(...);

#define SD_CS 5  // SD card chip select pin

void setup() {
  display.begin(THINKINK_TRICOLOR);
  
  if(!SD.begin(SD_CS)) {
    Serial.println("SD card failed!");
    return;
  }
  
  display.clearBuffer();
  
  // Load and draw BMP file
  ImageReturnCode stat;
  stat = reader.drawBMP("/image.bmp", display, 0, 0);
  
  if(stat == IMAGE_SUCCESS) {
    display.display();
  } else {
    Serial.print("Error loading image: ");
    Serial.println(stat);
  }
}
```

## Method 3: Create Image in Code (Simple Shapes)

For logos or simple graphics, you can draw directly:

```cpp
void setup() {
  display.begin(THINKINK_TRICOLOR);
  display.clearBuffer();
  
  // Draw a simple logo/icon
  display.fillCircle(50, 50, 30, EPD_BLACK);     // Circle
  display.fillTriangle(80, 40, 100, 70, 60, 70, EPD_RED); // Triangle
  display.drawRect(20, 100, 80, 40, EPD_BLACK);   // Rectangle
  
  display.display();
}
```

## Tri-Color Images

For tri-color (black, white, red) images, you need TWO bitmaps:

```cpp
const unsigned char blackLayer[] PROGMEM = { /* black pixels */ };
const unsigned char redLayer[] PROGMEM = { /* red pixels */ };

void setup() {
  display.begin(THINKINK_TRICOLOR);
  display.clearBuffer();
  
  // Draw black layer
  display.drawBitmap(0, 0, blackLayer, 100, 50, EPD_BLACK);
  
  // Draw red layer
  display.drawBitmap(0, 0, redLayer, 100, 50, EPD_RED);
  
  display.display();
}
```

## Image Specifications

**Display Resolution:** 264 x 176 pixels

**Supported Formats:**
- **Monochrome bitmap** - 1 bit per pixel (black/white)
- **Tri-color bitmap** - needs 2 separate arrays (black + red layers)

**File Size Calculation:**
- Monochrome: (width × height) ÷ 8 bytes
- Example: 264×176 = 46,464 pixels ÷ 8 = 5,808 bytes

## Tips

1. **Keep images simple** - e-ink has limited resolution
2. **High contrast works best** - avoid gray tones
3. **Use dithering** for photos - converts grayscale to patterns
4. **Test on computer first** - preview before uploading
5. **Memory limits** - ESP32 has limited RAM, keep images small or use PROGMEM

## Recommended Image Converter

**Best tool:** https://javl.github.io/image2cpp/
- Free online tool
- Easy to use
- Generates Arduino-ready code
- Preview before converting
- Supports multiple formats

## Example Workflow

1. Create/find your image (PNG, JPG)
2. Resize to 264×176 or smaller (use Photoshop, GIMP, etc.)
3. Convert to bitmap using image2cpp
4. Copy the C array code
5. Paste into your Arduino sketch
6. Call `drawBitmap()` to display
7. Upload and enjoy!

---

**Need help with a specific image?** Just provide it and I can help convert it!
