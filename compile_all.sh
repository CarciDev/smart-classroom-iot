#!/bin/bash
# Compile both Weather Station and Door Node

echo "🔨 Compiling all environments..."
echo ""

echo "1️⃣  Compiling Weather Station..."
pio run -e weather-station

if [ $? -eq 0 ]; then
    echo "✅ Weather Station compiled successfully"
else
    echo "❌ Weather Station compilation failed"
    exit 1
fi

echo ""
echo "2️⃣  Compiling Door Node..."
pio run -e door-node

if [ $? -eq 0 ]; then
    echo "✅ Door Node compiled successfully"
else
    echo "❌ Door Node compilation failed"
    exit 1
fi

echo ""
echo "✅ All environments compiled successfully!"
echo ""
echo "To upload:"
echo "  Weather Station: ./upload_weather_station.sh"
echo "  Door Node:       ./upload_door_node.sh"
