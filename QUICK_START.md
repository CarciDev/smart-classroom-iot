# Quick Start Guide - Admin Dashboard

## 🚀 Deployment (3 Steps)

### Step 1: Update API Keys

Both locations must have the **SAME** key!

**File 1**: `src/DoorNode/Web/WebPageRenderer.cpp` (line 461)
```javascript
const API_KEY='PUT-YOUR-SECURE-KEY-HERE';
```

**File 2**: `door-cloud-function/functions/index.js` (line 16)
```javascript
const ADMIN_API_KEY = "PUT-YOUR-SECURE-KEY-HERE";
```

💡 Generate a secure key: `openssl rand -hex 32`

---

### Step 2: Deploy Firebase Functions

```bash
cd door-cloud-function
firebase deploy --only functions
```

Wait for deployment to complete. You should see:
```
✔  Deploy complete!
```

---

### Step 3: Upload to ESP32

```bash
# From project root
pio run --target upload --environment door-node
```

---

## ✅ Verify Deployment

### Check Firebase Functions

```bash
firebase functions:log
```

### Test the Dashboard

1. Find ESP32 IP address (shown in serial monitor)
2. Open browser: `http://[IP-ADDRESS]/`
3. Login as admin
4. Click "🎛️ Admin Dashboard"
5. Click "🔄 Load All Users"

If you see users or "No users found" → **SUCCESS!** ✅

---

## 📱 Common Operations

### Add a User with Fingerprint

**NEW WORKFLOW (Recommended):**

```
1. Create Firebase user:
   Dashboard → Firebase Users → Add New User
   - User ID: "40123456"
   - Name: "Jane Doe"
   - Password: "secure123"
   - Role: Student
   - Click "Create User (No Fingerprint)"

2. Enroll fingerprint for that user:
   - Click "Edit" on the new user
   - Click "👆 Enroll Fingerprint Now"
   - Enter fingerprint ID (e.g., 1)
   - Follow LED instructions on sensor
   - Click "💾 Save Changes" to link fingerprint to user

3. Done! User can now login via:
   - Fingerprint scan (local, instant)
   - Web interface (ID + password)
   - LoRa authentication (remote)
```

**Why this workflow?**
- No "ghost" fingerprints with names that don't match Firebase users
- Fingerprint enrollment is linked to existing users
- Better tracking of who has what fingerprint ID

---

## 🔧 Troubleshooting

### "Error loading users"
- ✅ Check API keys match
- ✅ Verify Firebase functions deployed: `firebase deploy --only functions`
- ✅ Check browser console (F12)

### Fingerprint won't enroll
- ✅ Clean dry finger
- ✅ Watch LED colors
- ✅ Use same finger for both scans
- ✅ Try different finger

### Can't access /admin
- ✅ Login as admin first
- ✅ Check cookies enabled

---

## 🎯 Quick Reference

| URL | Description |
|-----|-------------|
| `http://[IP]/` | Main dashboard (login required) |
| `http://[IP]/admin` | Admin dashboard (admin only) |
| `http://[IP]/list` | View enrolled fingerprints |

| Fingerprint LED | Meaning |
|-----------------|---------|
| 🔵 BLUE Breathing | Ready for fingerprint |
| 🔵 BLUE Solid | Place finger |
| 🟣 PURPLE | Place same finger again |
| 🔵 BLUE Flash | ✅ Success |
| 🔴 RED Flash | ❌ Failed |

---

## 📚 Full Documentation

- **Admin Dashboard Guide**: [ADMIN_DASHBOARD_GUIDE.md](ADMIN_DASHBOARD_GUIDE.md)
- **API Documentation**: [door-cloud-function/ADMIN_API.md](door-cloud-function/ADMIN_API.md)
- **Implementation Details**: [IMPLEMENTATION_SUMMARY.md](IMPLEMENTATION_SUMMARY.md)

---

## 🆘 Need Help?

1. Check serial monitor for debug output
2. Check Firebase logs: `firebase functions:log`
3. Check browser console (F12 → Console tab)
4. Review error messages carefully
