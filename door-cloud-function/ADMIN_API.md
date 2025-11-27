# Admin CRUD API Documentation

This document describes the admin endpoints for managing users in the Firebase Realtime Database.

## Authentication

All admin endpoints require authentication via an API key. Include the API key in one of these ways:

1. **HTTP Header** (Recommended):
   ```
   X-Admin-API-Key: your-secure-admin-key-here
   ```

2. **Query Parameter**:
   ```
   ?apiKey=your-secure-admin-key-here
   ```

## Endpoints

Base URL: `https://<region>-<project-id>.cloudfunctions.net/`

### 1. Create User

**Endpoint:** `POST /createUser`

**Description:** Create a new user in the database

**Request Body:**
```json
{
  "userId": "40247907",
  "name": "John Doe",
  "password": "securepassword",
  "role": "student",
  "fingerprintId": 1
}
```

**Required Fields:**
- `userId` (string): Unique user ID (numerical)
- `name` (string): User's full name
- `password` (string): User's password
- `role` (string): Either "admin" or "student"

**Optional Fields:**
- `fingerprintId` (number): Fingerprint sensor ID (defaults to null)

**Success Response (201):**
```json
{
  "message": "User created successfully",
  "userId": "40247907",
  "user": {
    "name": "John Doe",
    "password": "securepassword",
    "role": "student",
    "fingerprintId": 1,
    "createdAt": "2025-11-26T12:00:00.000Z",
    "updatedAt": "2025-11-26T12:00:00.000Z"
  }
}
```

**Error Responses:**
- `400`: Missing required fields or invalid role
- `401`: Unauthorized (invalid API key)
- `409`: User with that ID already exists

**Example cURL:**
```bash
curl -X POST https://<region>-smartdoor-system.cloudfunctions.net/createUser \
  -H "Content-Type: application/json" \
  -H "X-Admin-API-Key: your-secure-admin-key-here" \
  -d '{
    "userId": "40247907",
    "name": "John Doe",
    "password": "securepassword",
    "role": "student",
    "fingerprintId": 1
  }'
```

---

### 2. Get All Users

**Endpoint:** `GET /getAllUsers`

**Description:** Retrieve all users from the database

**Success Response (200):**
```json
{
  "users": {
    "40247907": {
      "name": "John Doe",
      "password": "securepassword",
      "role": "student",
      "fingerprintId": 1,
      "createdAt": "2025-11-26T12:00:00.000Z",
      "updatedAt": "2025-11-26T12:00:00.000Z"
    },
    "40123456": {
      "name": "Admin User",
      "password": "admin123",
      "role": "admin",
      "fingerprintId": null,
      "createdAt": "2025-11-26T11:00:00.000Z",
      "updatedAt": "2025-11-26T11:00:00.000Z"
    }
  }
}
```

**Error Responses:**
- `401`: Unauthorized (invalid API key)

**Example cURL:**
```bash
curl -X GET https://<region>-smartdoor-system.cloudfunctions.net/getAllUsers \
  -H "X-Admin-API-Key: your-secure-admin-key-here"
```

---

### 3. Get Single User

**Endpoint:** `GET /getUser?userId=40247907` or `POST /getUser`

**Description:** Retrieve a specific user by ID

**Query Parameter (GET):**
- `userId` (string): User ID to retrieve

**Request Body (POST):**
```json
{
  "userId": "40247907"
}
```

**Success Response (200):**
```json
{
  "userId": "40247907",
  "user": {
    "name": "John Doe",
    "password": "securepassword",
    "role": "student",
    "fingerprintId": 1,
    "createdAt": "2025-11-26T12:00:00.000Z",
    "updatedAt": "2025-11-26T12:00:00.000Z"
  }
}
```

**Error Responses:**
- `400`: Missing userId parameter
- `401`: Unauthorized (invalid API key)
- `404`: User not found

**Example cURL:**
```bash
curl -X GET "https://<region>-smartdoor-system.cloudfunctions.net/getUser?userId=40247907" \
  -H "X-Admin-API-Key: your-secure-admin-key-here"
```

---

### 4. Update User

**Endpoint:** `POST /updateUser`

**Description:** Update an existing user's information

**Request Body:**
```json
{
  "userId": "40247907",
  "name": "Jane Doe",
  "password": "newpassword123",
  "role": "admin",
  "fingerprintId": 2
}
```

**Required Fields:**
- `userId` (string): User ID to update

**Optional Fields (only include fields you want to update):**
- `name` (string): New name
- `password` (string): New password
- `role` (string): New role ("admin" or "student")
- `fingerprintId` (number): New fingerprint ID

**Success Response (200):**
```json
{
  "message": "User updated successfully",
  "userId": "40247907",
  "user": {
    "name": "Jane Doe",
    "password": "newpassword123",
    "role": "admin",
    "fingerprintId": 2,
    "createdAt": "2025-11-26T12:00:00.000Z",
    "updatedAt": "2025-11-26T12:30:00.000Z"
  }
}
```

**Error Responses:**
- `400`: Missing userId or invalid role
- `401`: Unauthorized (invalid API key)
- `404`: User not found

**Example cURL:**
```bash
curl -X POST https://<region>-smartdoor-system.cloudfunctions.net/updateUser \
  -H "Content-Type: application/json" \
  -H "X-Admin-API-Key: your-secure-admin-key-here" \
  -d '{
    "userId": "40247907",
    "name": "Jane Doe",
    "role": "admin"
  }'
```

---

### 5. Delete User

**Endpoint:** `DELETE /deleteUser?userId=40247907` or `POST /deleteUser`

**Description:** Delete a user from the database

**Query Parameter (DELETE):**
- `userId` (string): User ID to delete

**Request Body (POST):**
```json
{
  "userId": "40247907"
}
```

**Success Response (200):**
```json
{
  "message": "User deleted successfully",
  "userId": "40247907",
  "deletedUser": {
    "name": "John Doe",
    "password": "securepassword",
    "role": "student",
    "fingerprintId": 1,
    "createdAt": "2025-11-26T12:00:00.000Z",
    "updatedAt": "2025-11-26T12:00:00.000Z"
  }
}
```

**Error Responses:**
- `400`: Missing userId parameter
- `401`: Unauthorized (invalid API key)
- `404`: User not found

**Example cURL:**
```bash
curl -X DELETE "https://<region>-smartdoor-system.cloudfunctions.net/deleteUser?userId=40247907" \
  -H "X-Admin-API-Key: your-secure-admin-key-here"
```

---

## Security Considerations

### IMPORTANT: Update the Admin API Key

Before deploying, you MUST update the API key in [index.js](functions/index.js:16):

```javascript
const ADMIN_API_KEY = "your-secure-admin-key-here"; // TODO: Replace with environment variable
```

**Recommended approach using environment variables:**

1. Set a Firebase environment variable:
   ```bash
   firebase functions:config:set admin.api_key="your-very-secure-random-key"
   ```

2. Update the code to use it:
   ```javascript
   const ADMIN_API_KEY = functions.config().admin.api_key;
   ```

3. Deploy the functions:
   ```bash
   firebase deploy --only functions
   ```

### Additional Security Recommendations

1. **Use Firebase Authentication**: For production, consider implementing Firebase Authentication with custom claims for admin users instead of a simple API key.

2. **HTTPS Only**: Always use HTTPS in production (Firebase Functions enforce this by default).

3. **Rate Limiting**: Consider implementing rate limiting to prevent abuse.

4. **Audit Logging**: Add logging for all admin operations for security auditing.

5. **Password Hashing**: Consider hashing passwords before storing them (currently stored in plaintext).

---

## Deployment

Deploy the functions to Firebase:

```bash
cd door-cloud-function
firebase deploy --only functions
```

After deployment, your endpoints will be available at:
```
https://<region>-smartdoor-system.cloudfunctions.net/<functionName>
```

---

## Testing with Postman or Similar Tools

1. **Set up headers:**
   - `Content-Type: application/json`
   - `X-Admin-API-Key: your-secure-admin-key-here`

2. **Test the endpoints** in this order:
   - Create a user
   - Get all users
   - Get the specific user
   - Update the user
   - Delete the user

3. **Verify in Firebase Console:**
   - Go to Firebase Console → Realtime Database
   - Check that users are being created/updated/deleted correctly
