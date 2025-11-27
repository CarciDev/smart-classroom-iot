# Admin Dashboard User Guide

## Overview

The Door Node system now features a comprehensive admin dashboard that allows administrators to manage users and fingerprints through an intuitive web interface. The system integrates both Firebase Realtime Database (for remote user storage) and local R503 fingerprint sensor storage.

## Accessing the System

### 1. Connect to the Door Node

1. **Find the IP Address**: The Door Node will display its IP address on the serial monitor when it boots up
2. **Open a web browser** and navigate to the IP address (e.g., `http://192.168.1.100`)

### 2. Login

The system supports two types of login:

#### Local Admin Login (Instant)
- **Username**: Defined in your configuration
- **Password**: Defined in your configuration
- Authenticates instantly without network delay

#### Remote LoRa Authentication (Students/Remote Admins)
- **Username**: Student ID or User ID (e.g., `40247907`)
- **Password**: User's password from Firebase database
- Sends authentication request via LoRaWAN to Firebase Cloud Function
- Shows a **loading spinner** while waiting for response
- Timeout after 15 seconds

## Admin Dashboard Features

### Accessing the Admin Dashboard

1. Login as an admin user
2. Click the **"🎛️ Admin Dashboard (User Management)"** button on the main page
3. Or navigate directly to `/admin`

### Dashboard Sections

The admin dashboard has two main sections:

#### 🔥 Firebase User Database
Manage users stored in the Firebase Realtime Database (cloud)

#### 👆 Local Fingerprint Database
Manage fingerprints stored on the R503 sensor (local device)

## Managing Firebase Users

### View All Users

1. Click **"🔄 Load All Users"** button
2. Users will be displayed with:
   - Full name
   - Role badge (ADMIN or STUDENT)
   - User ID
   - Associated fingerprint ID (if any)

### Add a New User

1. Click **"➕ Add New User"** button
2. Fill in the form:
   - **User ID**: Numerical student ID (e.g., `40247907`)
   - **Full Name**: User's full name (e.g., `John Doe`)
   - **Password**: Login password
   - **Role**: Select `Student` or `Admin`
   - **Fingerprint ID** (optional): If the user has a fingerprint enrolled, enter the slot number (1-127)
3. Click **"Create User"**
4. User will be created in Firebase and available for LoRa authentication

### Edit an Existing User

1. Click the **"Edit"** button next to a user
2. Modify any of the following:
   - Full name
   - Password (leave empty to keep current)
   - Role (Student/Admin)
   - Fingerprint ID
3. Click **"Update User"**

### Delete a User

1. Click the **"Delete"** button next to a user
2. Confirm the deletion
3. User will be removed from Firebase database

## Managing Local Fingerprints

### Enroll a New Fingerprint

1. Switch to the **"Fingerprint Local DB"** tab
2. Under **"➕ Enroll New"**, fill in:
   - **Student Name**: Name to associate with this fingerprint
   - **Fingerprint ID**: Unique slot number (1-127)
3. Click **"Enroll Fingerprint"**
4. **Follow the LED instructions** on the R503 sensor:
   - 🔵 **BLUE LED** - Place finger on sensor
   - **LED OFF** - Remove finger
   - 🟣 **PURPLE LED** - Place SAME finger again
   - 🔵 **BLUE FLASHING** - Success! ✓
   - 🔴 **RED FLASHING** - Failed, try again ✗
5. The fingerprint is now stored locally on the device

### View Enrolled Fingerprints

1. Click **"📋 View All Enrolled Fingerprints"**
2. See a table of all enrolled fingerprints with:
   - Fingerprint ID
   - Student Name
   - Enrollment Status

### Delete a Fingerprint

1. Under **"🗑️ Delete Existing"**, enter:
   - **Fingerprint ID**: The slot number to delete
2. Click **"Delete Fingerprint"**
3. The fingerprint will be removed from the R503 sensor

### Delete All Fingerprints

⚠️ **WARNING**: This action cannot be undone!

1. Click **"⚠️ Delete ALL Fingerprints"**
2. Confirm the action
3. All fingerprints will be erased from the sensor

## Best Practices: Syncing Firebase and Fingerprints

For optimal user management, follow this workflow:

### Adding a New User with Fingerprint

1. **Enroll the fingerprint first** (Local Fingerprint DB):
   - Choose a fingerprint ID (e.g., `1`)
   - Enroll the user's fingerprint
   - Note the fingerprint ID

2. **Create the Firebase user** (Firebase User DB):
   - Use the same name
   - Enter their student ID as the User ID
   - Set a password
   - Enter the fingerprint ID from step 1
   - Select their role

3. **Result**: The user can now:
   - Authenticate via fingerprint (local, instant)
   - Login via web interface with password
   - Authenticate remotely via LoRaWAN

### Removing a User Completely

1. **Delete from Firebase** first (preserves fingerprint temporarily)
2. **Delete the fingerprint** from local storage
3. This ensures no authentication method remains

## User Experience Improvements

### Loading Spinner

When authenticating via LoRaWAN, users now see an animated loading spinner instead of a blank page or confusing text. The spinner appears during:
- Initial authentication request
- Waiting for cloud function response
- Network communication

### Clean Error Handling

- **Timeout**: If authentication takes >15 seconds, user is redirected with a timeout error
- **Invalid credentials**: Clear error message on login page
- **Network errors**: Informative error messages

### No More Garbage ASCII Values

All string operations now properly handle:
- Null-termination in display rendering
- Proper `snprintf` usage with size limits
- Clean HTML generation without buffer overflows
- UTF-8 compatible emoji rendering

## Firebase Cloud Functions API

The admin dashboard connects to your Firebase Cloud Functions:

**Base URL**: `https://us-central1-smartdoor-system.cloudfunctions.net`

**Required Configuration**:
1. Update the API key in [WebPageRenderer.cpp](src/DoorNode/Web/WebPageRenderer.cpp#L461):
   ```javascript
   const API_KEY='your-secure-admin-key-here';
   ```

2. Make sure it matches the key in [door-cloud-function/functions/index.js](door-cloud-function/functions/index.js#L16):
   ```javascript
   const ADMIN_API_KEY = "your-secure-admin-key-here";
   ```

## Troubleshooting

### "Error loading users" in dashboard

- Check that Firebase functions are deployed: `firebase deploy --only functions`
- Verify the API key matches between the ESP32 code and Firebase function
- Check browser console for CORS errors

### Fingerprint enrollment fails

- Ensure finger is clean and dry
- Watch the LED indicators carefully
- Make sure to use the exact same finger placement for both scans
- Try a different finger if one consistently fails

### LoRa authentication timeout

- Check that the door node is connected to TTN (check serial monitor)
- Verify Firebase function receives the uplink (check Firebase function logs)
- Ensure downlink is being sent (check TTN console)
- 15 second timeout is normal for LoRaWAN - consider local auth for faster access

### Cannot access /admin page

- Ensure you're logged in as an admin user
- Local admin login grants immediate admin access
- Check browser cookies are enabled

## Security Notes

1. **Change the default API key** before deployment
2. **Use HTTPS in production** (Firebase Functions automatically use HTTPS)
3. **Keep WiFi credentials secure** - they're currently hardcoded in [WebServerManager.h](src/DoorNode/Web/WebServerManager.h#L13-14)
4. **Admin password**: Update in your configuration file
5. **Firebase Security Rules**: Consider adding database security rules in Firebase Console

## Additional Features

### Password Display Toggle

All authenticated users (admin and students) can toggle the password display on the e-ink screen:
- Useful for temporary room access
- Can be enabled/disabled via the web interface
- Only visible on the physical e-ink display

### Room Status Monitoring

The main dashboard shows:
- Current occupancy
- Comfort score (based on temperature and humidity)
- Real-time temperature and humidity
- Next scheduled class
- Door status (open/closed)
- Data freshness indicator

## Technical Architecture

```
┌─────────────────────────────────────────────────┐
│                User Actions                      │
└────────┬────────────────────────────────────────┘
         │
         ├─→ Web Interface (ESP32 WebServer)
         │   ├─→ Firebase CRUD Operations
         │   │   └─→ Cloud Functions API
         │   │       └─→ Firebase Realtime DB
         │   │
         │   └─→ Local Fingerprint Operations
         │       └─→ R503 Sensor (local storage)
         │
         ├─→ Fingerprint Scanner
         │   └─→ R503 Sensor (direct)
         │
         └─→ LoRaWAN Authentication
             ├─→ TTN (The Things Network)
             └─→ Cloud Function Webhook
                 └─→ Firebase Realtime DB
```

## Support

For issues or questions:
1. Check the serial monitor for debug information
2. Review Firebase function logs: `firebase functions:log`
3. Check TTN console for LoRa traffic
4. Verify network connectivity (WiFi, LoRa)
