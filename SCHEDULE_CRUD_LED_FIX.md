# Schedule CRUD LED Status Fix

## Problem
When performing CRUD operations on the schedule (especially deleting a class that's currently in session), the LED/status indicator on the Door Node doesn't update immediately. The LED continues to show the "IN_SESSION" status (purple) even though the class was deleted from Firebase.

## Root Cause
The Door Node caches the schedule data locally in the `ScheduleManager` class. The schedule is only loaded once during initialization in the `begin()` method. When you delete a class via the admin dashboard:

1. The schedule is updated in Firebase ✅
2. The Door Node continues using its cached schedule data ❌
3. `isClassInSession()` checks the old cached data ❌
4. LED status remains stuck showing "IN_SESSION" ❌

The `ScheduleManager::refreshSchedule()` method existed but was **never called** in the update loop.

## Solution Implemented

### 1. Automatic Periodic Refresh (Every 5 Minutes)
**File:** `src/DoorNode_New.cpp`

Added call to `scheduler->refreshSchedule()` in the main update loop:

```cpp
// 5. Update Schedule Display
// Refresh schedule from Firebase periodically (every 5 minutes)
if (scheduler)
{
    scheduler->refreshSchedule();
}
```

The `refreshSchedule()` method checks if 5 minutes have elapsed since the last fetch and automatically pulls updated data from Firebase.

### 2. Force Refresh API Endpoint
**Files Modified:**
- `include/DoorNode.h` - Added `forceScheduleRefresh()` method
- `src/DoorNode_New.cpp` - Implemented the method
- `src/DoorNode/Web/WebServerManager.h` - Added endpoint declaration
- `src/DoorNode/Web/WebServerManager.cpp` - Implemented `/api/refresh-schedule` endpoint

Added new API endpoint that allows admins to trigger an immediate schedule refresh:

```cpp
void DoorNode::forceScheduleRefresh()
{
    if (scheduler)
    {
        Serial.println("🔄 Force refreshing schedule from Firebase...");
        scheduler->loadSchedule(nullptr);
        
        // Update display to reflect new schedule
        if (displayRenderer && !passwordVisible)
        {
            pendingOccupancyUpdate = true;
        }
        
        Serial.println("✓ Schedule refresh complete");
    }
}
```

### 3. Admin Dashboard UI Button
**File:** `src/DoorNode/Web/WebPageRenderer.cpp`

Added "Force Device Refresh" button to the Schedule Management section:

```html
<button onclick='refreshDeviceSchedule()'>⚡ Force Device Refresh</button>
```

JavaScript function:
```javascript
async function refreshDeviceSchedule(){
    if(!confirm('Force the Door Node device to refresh its schedule cache from Firebase immediately?'))return;
    const res = await fetch('/api/refresh-schedule', {method:'POST'});
    if(res.ok){
        alert('✓ Device schedule refreshed successfully! The LED status should update within a few seconds.');
    }
}
```

## How to Use

### Automatic Refresh (Recommended)
- The schedule automatically refreshes every 5 minutes
- No user action required
- LED status will update within 5 minutes of any schedule changes

### Manual Force Refresh (Immediate)
1. Open Admin Dashboard (http://your-device-ip/admin)
2. Click "Class Schedule" tab
3. After making changes to the schedule, click "⚡ Force Device Refresh"
4. Confirm the action
5. LED status updates immediately

## Technical Details

### Schedule Refresh Logic
The `ScheduleManager::refreshSchedule()` method in `src/DoorNode/Schedule/ScheduleManager.cpp`:

```cpp
void ScheduleManager::refreshSchedule()
{
    // Refresh schedule every 5 minutes
    if (millis() - lastFetchTime > 300000)
    {
        Serial.println("🔄 Refreshing schedule from Firebase...");
        loadSchedule(nullptr);
    }
}
```

### LED Status Determination
The `StateManager::updateStatusLED()` method checks schedule state:

```cpp
case STATE_IN_SESSION:
    // Purple solid - Class in session
    setLED(LED_SOLID, 128, 0, 128);
    break;
```

The `isClassInSession()` method is called every loop iteration to determine room state:

```cpp
RoomState StateManager::determineRoomState(uint8_t occupancy, unsigned long lastPacketTime)
{
    // Check if class is in session (highest priority after no signal)
    if (scheduler && scheduler->isClassInSession())
    {
        return STATE_IN_SESSION;
    }
    // ... other states
}
```

## Testing

### Test Scenario 1: Delete Current Class
1. Note current time (e.g., 2:30 PM)
2. Ensure a class is scheduled and active (LED should be purple)
3. Delete that class from admin dashboard
4. Click "Force Device Refresh"
5. **Expected:** LED changes from purple to blue within 2-3 seconds

### Test Scenario 2: Automatic Refresh
1. Schedule a class for a future time
2. Wait until class starts (LED turns purple)
3. Delete the class from admin dashboard
4. Wait up to 5 minutes
5. **Expected:** LED automatically updates to blue

### Test Scenario 3: Add New Class
1. Current time: No class in session (LED blue)
2. Add a new class that starts now
3. Click "Force Device Refresh"
4. **Expected:** LED changes from blue to purple

## LED Status Color Reference

| Status | Color | RGB | Meaning |
|--------|-------|-----|---------|
| Available | Blue (Solid) | (0, 0, 255) | Room is free, no class in session |
| In Session | Purple (Solid) | (128, 0, 128) | Class is currently in session |
| No Signal | Off | (0, 0, 0) | No data from sensors |
| Warning | Yellow (Blinking) | (255, 255, 0) | Notification warning |
| Alert | Red/Orange/White (Fast Flash) | Multi-color | Critical notification |

## Files Modified

1. `src/DoorNode_New.cpp` - Added automatic refresh call in update loop and implemented forceScheduleRefresh()
2. `include/DoorNode.h` - Added forceScheduleRefresh() method declaration
3. `src/DoorNode/Web/WebServerManager.h` - Added handleRefreshSchedule() declaration
4. `src/DoorNode/Web/WebServerManager.cpp` - Implemented /api/refresh-schedule endpoint
5. `src/DoorNode/Web/WebPageRenderer.cpp` - Added Force Refresh button and JavaScript function

## Future Enhancements

1. **WebSocket Push Notifications**: Instead of polling every 5 minutes, implement Firebase real-time database listeners to push updates immediately
2. **Shorter Refresh Interval**: Consider reducing from 5 minutes to 1-2 minutes for faster automatic updates
3. **Visual Feedback**: Add a "Last Updated" timestamp on the display to show when schedule was last synced
4. **Conflict Detection**: Detect and notify if manual changes were made to the local schedule while Firebase was unreachable
