#!/bin/bash
# Upload Weather Station firmware
# Automatically finds the correct USB port

echo "🌦️  Compiling Weather Station..."
pio run -e weather-station

if [ $? -eq 0 ]; then
    echo "✅ Compilation successful"
    echo ""
    echo "📡 Looking for Weather Station ESP32..."
    
    # Try to find the device by checking all USB serial ports
    # The Weather Station should be the first one or you can specify manually
    PORT=$(pio device list | grep -E "/dev/cu.usbserial|/dev/cu.SLAB_USBtoUART|/dev/cu.wchusbserial" | head -n 1 | awk '{print $1}')
    
    if [ -z "$PORT" ]; then
        echo "❌ No ESP32 device found on USB"
        echo "Available ports:"
        pio device list
        exit 1
    fi
    
    echo "📍 Found device at: $PORT"
    echo "⬆️  Uploading to Weather Station..."
    pio run -e weather-station -t upload --upload-port "$PORT"
    
    if [ $? -eq 0 ]; then
        echo ""
        echo "✅ Weather Station upload complete!"
        echo "🔍 Opening serial monitor..."
        sleep 2
        pio device monitor -p "$PORT" -b 115200
    else
        echo "❌ Upload failed"
        exit 1
    fi
else
    echo "❌ Compilation failed"
    exit 1
fi
