#!/bin/bash
# Upload to both devices sequentially with user prompts

echo "🔨 Compiling both environments..."
pio run -e weather-station -e door-node

if [ $? -ne 0 ]; then
    echo "❌ Compilation failed"
    exit 1
fi

echo ""
echo "✅ Compilation successful!"
echo ""
echo "===================="
echo "WEATHER STATION"
echo "===================="
echo "1. Disconnect Door Node (if connected)"
echo "2. Connect Weather Station ESP32 via USB"
echo "3. Press Enter when ready..."
read

./upload_weather_station.sh

if [ $? -ne 0 ]; then
    echo "❌ Weather Station upload failed"
    exit 1
fi

echo ""
echo "===================="
echo "DOOR NODE"
echo "===================="
echo "1. Disconnect Weather Station"
echo "2. Connect Door Node ESP32 via USB"
echo "3. Press Enter when ready..."
read

./upload_door_node.sh

echo ""
echo "✅ Both devices uploaded successfully!"
