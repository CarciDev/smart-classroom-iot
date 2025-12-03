# Door Password Management

Complete guide for managing the door password both via the web interface and API.

---

## 🌐 Web Interface (Admin Dashboard)

### Accessing Password Management

1. Navigate to: `http://<device-ip>/admin`
2. Sign in as Admin:
   - Username: `admin`
   - Password: `admin`
3. Click **"🔐 Door Password"** Tab

---

### Features

#### 📋 View Current Password

**Load Password:**
1. Click the **"🔄 Load Password"** button
2. The password field will populate with the actual password
3. Status indicator shows:
   - ⚠️ **Using default password** (if still 123456)
   - ✓ **Custom password set** (if changed)

**Toggle Visibility:**
- Click the **👁️ eye icon** to show/hide the password
- First click automatically loads the password

**Security:**
- Password is masked by default (`••••••`)
- Only revealed when explicitly requested
- Requires admin authentication

---

#### ✏️ Update Password

**Change Password:**
1. Enter new 6-digit password in the input field
2. Click **"💾 Update Password"** button
3. Confirm the change in the popup dialog
4. Password is saved to device storage (ESP32 NVS)

**Reset to Default:**
1. Click **"🔄 Reset to Default (123456)"** button
2. Confirm the reset
3. Password will be changed back to `123456`

---

### Password Requirements

#### ✅ Valid Password Format
- **Exactly 6 characters** long
- **Only digits** (0-9)
- **No spaces** or special characters
- **Range:** 000000 to 999999

#### Examples

**Valid:**
- ✅ `123456` - Default password
- ✅ `000000` - All zeros
- ✅ `999999` - All nines
- ✅ `654321` - Reverse default

**Invalid:**
- ❌ `12345` - Too short (5 digits)
- ❌ `1234567` - Too long (7 digits)
- ❌ `12345a` - Contains letter
- ❌ `12 34 56` - Contains spaces

---

### Visual Indicators

#### Status Messages

**Loading:**
```
🔄 Loading...
```

**Success (Default):**
```
⚠️ Using default password
```

**Success (Custom):**
```
✓ Custom password set
```

**Error:**
```
✗ Error: <error message>
```

---

### Usage Examples

#### Example 1: First Time Setup
```
1. Login as admin
2. Go to admin dashboard
3. Click "🔐 Door Password" tab
4. Click "🔄 Load Password"
   → Shows: "⚠️ Using default password"
   → Password field shows: 123456
5. Enter new password: 987654
6. Click "💾 Update Password"
7. Confirm change
   → Success message: "✓ Password updated successfully"
```

#### Example 2: Checking Current Password
```
1. Navigate to password tab
2. Click 👁️ eye icon
   → Password automatically loads and displays
3. Copy password if needed
4. Click 👁️ again to hide
```

#### Example 3: Reset to Default
```
1. Navigate to password tab
2. Click "🔄 Reset to Default (123456)"
3. Confirm reset
   → Password changes to 123456
   → Status shows: "⚠️ Using default password"
```

---

## 🔌 API Reference

### 1. Reveal Current Password

**GET** `/api/password`

Reveals the current door password. Admin-only operation.

**Authentication:** Required (Admin role)

**Response:**
```json
{
  "password": "123456",
  "isDefault": true
}
```

**Example (cURL):**
```bash
curl -X GET http://192.168.x.x/api/password \
  -H "Cookie: session=your_session_token"
```

**Example (JavaScript):**
```javascript
fetch('/api/password', {
  method: 'GET',
  credentials: 'include'
})
.then(response => response.json())
.then(data => {
  console.log('Current password:', data.password);
  console.log('Is default:', data.isDefault);
});
```

---

### 2. Update Password

**POST** `/api/password`

Updates the door password. Admin-only operation.

**Authentication:** Required (Admin role)

**Parameters:**
- `password` (string, required): New 6-digit password (000000-999999)

**Response (Success):**
```json
{
  "success": true,
  "message": "Password updated successfully"
}
```

**Response (Error - Invalid Format):**
```json
{
  "error": "Invalid password format. Must be exactly 6 digits (000000-999999)"
}
```

**Example (cURL):**
```bash
curl -X POST http://192.168.x.x/api/password \
  -H "Cookie: session=your_session_token" \
  -d "password=654321"
```

**Example (JavaScript):**
```javascript
fetch('/api/password', {
  method: 'POST',
  credentials: 'include',
  headers: {
    'Content-Type': 'application/x-www-form-urlencoded'
  },
  body: 'password=654321'
})
.then(response => response.json())
.then(data => {
  if (data.success) {
    console.log('Password updated!');
  }
});
```

---

## 🔒 Security Features

### Admin-Only Access
- Password management tab only visible to admins
- API endpoints require admin authentication
- Student users cannot access this section
- Non-admin users receive: `{"error": "Forbidden - Admin Access Only"}`

### Security Notice
A warning banner is displayed:
```
⚠️ Security Notice: Only admins can view or change the password.
The password is never exposed in public endpoints.
```

### Password Privacy
- Password is **never** sent in URL parameters
- Password is **only** revealed on explicit request
- Password is **never** exposed in:
  - Homepage display
  - User listings
  - Public API endpoints
- All operations are logged in Serial Monitor

### Data Storage
- Password stored in **ESP32 NVS** (Non-Volatile Storage)
- Namespace: `door_security`
- Key: `door_pwd`
- Persists across reboots and firmware updates
- Default password: `123456` (set on first boot)

---

## 🧪 Testing

### Test Password Reveal
```bash
# Login first, capture cookie
curl -c cookies.txt -X POST http://192.168.x.x/login \
  -d "username=admin&password=admin"

# Reveal password
curl -b cookies.txt http://192.168.x.x/api/password
```

### Test Password Update
```bash
# Update password
curl -b cookies.txt -X POST http://192.168.x.x/api/password \
  -d "password=111111"

# Verify update
curl -b cookies.txt http://192.168.x.x/api/password
```

### Test Validation
```bash
# Should fail - too short
curl -b cookies.txt -X POST http://192.168.x.x/api/password \
  -d "password=12345"

# Should fail - contains letter
curl -b cookies.txt -X POST http://192.168.x.x/api/password \
  -d "password=12345a"

# Should succeed
curl -b cookies.txt -X POST http://192.168.x.x/api/password \
  -d "password=999999"
```

---

## 🔍 Troubleshooting

### ❌ "Access denied. Admin privileges required."
**Problem:** Not logged in as admin or session expired  
**Solution:**
1. Logout and login again with admin credentials
2. Ensure using `admin/admin` not `student/student`

### ❌ "Invalid format. Must be exactly 6 digits."
**Problem:** Password doesn't meet requirements  
**Solution:**
1. Check password length (must be exactly 6)
2. Ensure only numbers (0-9)
3. Remove spaces or special characters

### ❌ "Password manager not available"
**Problem:** Backend module not initialized  
**Solution:**
1. Check Serial Monitor for initialization errors
2. Reboot the device
3. Check NVS storage is not full

### ⚠️ Password Won't Load
**Problem:** Network error or timeout  
**Solution:**
1. Check WiFi connection
2. Refresh the page
3. Check browser console for errors (F12)

---

## 📝 Serial Monitor Output

When using password management, you'll see:

**Password Manager Init:**
```
=== Password Manager Init ===
  ✓ Loaded password from NVS: 123456
  ✓ Password Manager initialized (using default password)
```

**Password Revealed:**
```
  ℹ️  Admin revealed door password via API
```

**Password Updated:**
```
  ✓ Password updated: 654321
  ✓ Admin updated door password to: 654321
```

**Invalid Update:**
```
  ✗ Invalid password format: 12345
  ✗ Failed to update door password
```

---

## 💡 Best Practices

### 🔐 Security
1. **Change default password** immediately after setup
2. **Use unique password** (don't reuse from other systems)
3. **Don't share password** publicly
4. **Rotate password** periodically

### 📋 Documentation
1. **Record password changes** in your security log
2. **Notify users** when password changes
3. **Keep backup** of current password in secure location

### 🛠️ Maintenance
1. **Test password** after update (try fingerprint auth)
2. **Monitor Serial output** for errors
3. **Keep admin credentials** secure

---

## 📚 Implementation Details

### Code Files
- **PasswordManager.h/cpp**: Core password management logic
- **DoorNode_New.cpp**: Integration with main system
- **WebServerManager.cpp**: API endpoint handlers
- **WebPageRenderer.cpp**: UI section and JavaScript

### JavaScript Functions
```javascript
loadPassword()              // Fetch and display current password
togglePasswordVisibility()  // Show/hide password
updatePassword()            // Update password via API
resetToDefault()            // Reset to 123456
```

### CSS Styling
The password section uses:
- Purple gradient button theme (`#667eea` to `#764ba2`)
- Monospace font for password fields
- Letter-spacing for better readability
- Responsive flex layout with wrapping
