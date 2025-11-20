#!/bin/bash
# Upload Door Node firmware
# Automatically finds the correct USB port

echo "🚪 Compiling Door Node..."
pio run -e door-node

if [ $? -eq 0 ]; then
    echo "✅ Compilation successful"
    echo ""
    echo "📡 Looking for Door Node ESP32..."
    
    # Try to find the device by checking all USB serial ports
    PORT=$(pio device list | grep -E "/dev/cu.usbserial|/dev/cu.SLAB_USBtoUART|/dev/cu.wchusbserial" | tail -n 1 | awk '{print $1}')
    
    if [ -z "$PORT" ]; then
        echo "❌ No ESP32 device found on USB"
        echo "Available ports:"
        pio device list
        exit 1
    fi
    
    echo "📍 Found device at: $PORT"
    echo "⬆️  Uploading to Door Node..."
    pio run -e door-node -t upload --upload-port "$PORT"
    
    if [ $? -eq 0 ]; then
        echo ""
        echo "✅ Door Node upload complete!"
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
