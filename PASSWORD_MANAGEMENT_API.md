# Door Password Management API

## Overview
The door password is now stored **locally** on the device in NVS (Non-Volatile Storage) and can be managed by admins through secure API endpoints.

## Security Features
- ✅ Password stored in ESP32 NVS (persists across reboots)
- ✅ Admin-only access (requires admin authentication)
- ✅ Password format validation (exactly 6 digits)
- ✅ Cannot retrieve password without explicit reveal action
- ✅ Audit logging for all password operations

## API Endpoints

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

## Password Requirements
- Must be **exactly 6 characters** long
- All characters must be **digits** (0-9)
- Valid range: `000000` to `999999`

**Valid Examples:**
- ✅ `123456`
- ✅ `000000`
- ✅ `999999`
- ✅ `654321`

**Invalid Examples:**
- ❌ `12345` (too short)
- ❌ `1234567` (too long)
- ❌ `12345a` (contains letter)
- ❌ `12 45 6` (contains spaces)

---

## Security Notes

### Admin-Only Access
Both endpoints require:
1. Valid authentication session
2. Admin role (not available to student users)

Non-admin users will receive:
```json
{
  "error": "Forbidden - Admin Access Only"
}
```

### Password Privacy
- The password is **never** exposed in:
  - Homepage display
  - User listings
  - Public API endpoints
- Password can only be revealed through explicit `GET /api/password` request
- Password updates are logged with timestamp and user info

### Storage
- Password is stored in ESP32 **NVS (Non-Volatile Storage)**
- Persists across device reboots and power cycles
- Default password: `123456` (set on first boot)
- Password survives firmware updates (unless NVS is erased)

---

## Usage Flow

### Initial Setup
```javascript
// 1. Login as admin
fetch('/login', {
  method: 'POST',
  body: 'username=admin&password=admin'
});

// 2. Check current password
fetch('/api/password', { credentials: 'include' })
  .then(r => r.json())
  .then(data => console.log('Current:', data.password));

// 3. Update to custom password
fetch('/api/password', {
  method: 'POST',
  credentials: 'include',
  body: 'password=987654'
});
```

### Password Recovery
If you forget the password:
1. Login as admin via web interface
2. Use `GET /api/password` to reveal current password
3. Update to new password if needed

---

## Implementation Details

### Code Files
- **PasswordManager.h/cpp**: Core password management logic
- **DoorNode_New.cpp**: Integration with main system
- **WebServerManager.cpp**: API endpoint handlers

### NVS Storage
- **Namespace**: `door_security`
- **Key**: `door_pwd`
- **Type**: String (6 characters)

### Initialization
```cpp
// Password manager automatically initializes on boot
passwordManager = new PasswordManager();
if (passwordManager->begin()) {
  // Loaded from NVS or set to default
}
```

---

## Testing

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

## Serial Monitor Output

When operations occur, you'll see:

**Password Manager Init:**
```
=== Password Manager Init ===
  ✓ Loaded password from NVS: 123456
  ✓ Password Manager initialized (using default password)
```

**Password Reveal:**
```
  ℹ️  Admin revealed door password via API
```

**Password Update:**
```
  ✓ Password updated: 654321
  ✓ Admin updated door password to: 654321
```

**Invalid Update:**
```
  ✗ Invalid password format: 12345
  ✗ Failed to update door password
```
