#!/bin/bash
# Monitor Weather Station serial output

echo "🌦️  Looking for Weather Station..."

PORT=$(pio device list | grep -E "/dev/cu.usbserial|/dev/cu.SLAB_USBtoUART|/dev/cu.wchusbserial" | head -n 1 | awk '{print $1}')

if [ -z "$PORT" ]; then
    echo "❌ No ESP32 device found"
    echo "Available ports:"
    pio device list
    exit 1
fi

echo "📍 Monitoring: $PORT"
echo "Press Ctrl+C to exit"
echo ""
pio device monitor -p "$PORT" -b 115200
