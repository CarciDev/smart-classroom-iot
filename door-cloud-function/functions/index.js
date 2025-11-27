const {onRequest} = require("firebase-functions/v2/https");
const admin = require("firebase-admin");
const axios = require("axios");

admin.initializeApp({
  databaseURL: "https://smartdoor-system-default-rtdb.firebaseio.com"
});
const db = admin.database();

// TTN v3 Configuration
const TTN_APP_ID = "door-node-app";
const TTN_API_KEY = "NNSXS.MWD4DTG4C377X3C3RCXRKQDG7X4SR4EYAPWY7WA.ANHM7H7AR75UHH2FPLUL7FQ6D2DYDKVGLDZCA4NIEHV44JP5VULQ";
const TTN_REGION = "nam1"; // North America

// Admin API Key - In production, use Firebase Auth or a more secure method
const ADMIN_API_KEY = "597e7815da0379d9f2bde413697e3c6feac49e054425a53daa1dabff7a0717c2"; // TODO: Replace with environment variable

// Middleware to verify admin authentication
const verifyAdmin = (req, res) => {
  const apiKey = req.headers['x-admin-api-key'] || req.query.apiKey;
  if (!apiKey || apiKey !== ADMIN_API_KEY) {
    res.status(401).json({ error: "Unauthorized - Invalid API key" });
    return false;
  }
  return true;
};

exports.handleUplink = onRequest({cors: true}, async (req, res) => {
    try {
        const body = req.body;
        const requestId = Math.random().toString(36).substring(7);
        console.log(`=== Webhook Received [${requestId}] ===`);
        console.log(`Timestamp: ${new Date().toISOString()}`);

        // 1. Check if this is a valid uplink
        if (!body.uplink_message || !body.uplink_message.frm_payload) {
            console.log("❌ No uplink_message or frm_payload - Keep-alive packet");
            return res.status(200).send("Keep-alive / No payload");
        }

        const deviceId = body.end_device_ids?.device_id || "unknown";
        console.log(`Device: ${deviceId}`);

        // 2. Decode Payload (Base64 -> String)
        // Payload format: "a:userId:password" (e.g., "a:40247907:admin")
        const payloadRaw = Buffer.from(body.uplink_message.frm_payload, 'base64').toString();
        console.log(`Payload (raw): ${payloadRaw}`);
        console.log(`Received: ${payloadRaw} from ${deviceId}`);

        const parts = payloadRaw.split(':');
        if (parts[0] !== 'a' || parts.length < 3) {
            console.log(`❌ Invalid packet format: ${payloadRaw}`);
            return res.status(200).send("Ignored non-auth packet");
        }

        const userId = parts[1];  // Now expecting numerical ID like "40247907"
        const password = parts[2];
        console.log(`🔐 Auth attempt for user ID: "${userId}"`);

        // 3. Check Firebase - Direct lookup by user ID
        const snapshot = await db.ref(`users/${userId}`).once('value');
        const user = snapshot.val();

        let success = 0;
        let role = 0; // 0=None, 1=Student, 2=Admin

        if (!user) {
            console.log(`❌ User ID not found: "${userId}"`);
        } else {
            console.log(`✓ User found: ${user.name} (role: ${user.role})`);

            // Check if password field exists
            if (!user.password) {
                console.log(`❌ User has no password field in database!`);
                console.log(`   Input password: "${password}" (length: ${password.length})`);
            } else {
                console.log(`   DB password: "${user.password}" (length: ${user.password.length})`);
                console.log(`   Input password: "${password}" (length: ${password.length})`);

                if (user.password !== password) {
                    console.log(`❌ Password mismatch!`);
                } else {
                    success = 1;
                    role = (user.role === 'admin') ? 2 : 1;
                    console.log(`✅ Auth Success: ${user.name} is ${user.role} (success=${success}, role=${role})`);
                }
            }
        }

        // 4. Send Downlink via TTN v3 API
        // IMPORTANT: TTN v3 requires using the Downlink API, not webhook response

        // Payload: [Success(0/1), Role(0/1/2)]
        const downlinkPayload = Buffer.from([success, role]).toString('base64');
        console.log(`📤 Preparing downlink: success=${success}, role=${role} (${downlinkPayload})`);

        // Replace downlink queue (instead of push/append)
        const ttnUrl = `https://${TTN_REGION}.cloud.thethings.network/api/v3/as/applications/${TTN_APP_ID}/devices/${deviceId}/down/replace`;

        const downlinkRequest = {
            downlinks: [{
                f_port: 1,
                frm_payload: downlinkPayload,
                priority: "HIGHEST",
                confirmed: false
            }]
        };

        console.log(`📡 Replacing downlink queue via TTN API: ${ttnUrl}`);

        try {
            const ttnResponse = await axios.post(ttnUrl, downlinkRequest, {
                headers: {
                    'Authorization': `Bearer ${TTN_API_KEY}`,
                    'Content-Type': 'application/json'
                }
            });
            console.log(`✅ Downlink queue replaced successfully! Status: ${ttnResponse.status}`);
        } catch (ttnError) {
            console.error(`❌ Failed to queue downlink:`, ttnError.response?.data || ttnError.message);
            console.error(`   Status: ${ttnError.response?.status}`);
        }

        console.log(`=== Request Complete [${requestId}] ===\n`);
        res.status(200).send("OK");

    } catch (error) {
        console.error("❌ ERROR:", error.message || error);
        console.error(error.stack);
        res.status(500).send("Error");
    }
});

// ============================================
// ADMIN CRUD ENDPOINTS
// ============================================

// CREATE - Add a new user
exports.createUser = onRequest({cors: true}, async (req, res) => {
    if (!verifyAdmin(req, res)) return;

    try {
        const { userId, name, password, role, fingerprintId } = req.body;

        if (!userId || !name || !password || !role) {
            return res.status(400).json({
                error: "Missing required fields: userId, name, password, role"
            });
        }

        if (role !== 'admin' && role !== 'student') {
            return res.status(400).json({
                error: "Invalid role. Must be 'admin' or 'student'"
            });
        }

        const userRef = db.ref(`users/${userId}`);
        const snapshot = await userRef.once('value');

        if (snapshot.exists()) {
            return res.status(409).json({
                error: `User with ID ${userId} already exists`
            });
        }

        const userData = {
            name,
            password,
            role,
            fingerprintId: fingerprintId || null,
            createdAt: new Date().toISOString(),
            updatedAt: new Date().toISOString()
        };

        await userRef.set(userData);

        res.status(201).json({
            message: "User created successfully",
            userId,
            user: userData
        });

    } catch (error) {
        console.error("Error creating user:", error);
        res.status(500).json({ error: error.message });
    }
});

// READ - Get all users
exports.getAllUsers = onRequest({cors: true}, async (req, res) => {
    if (!verifyAdmin(req, res)) return;

    try {
        const snapshot = await db.ref('users').once('value');
        const users = snapshot.val();

        if (!users) {
            return res.status(200).json({ users: {} });
        }

        res.status(200).json({ users });

    } catch (error) {
        console.error("Error fetching users:", error);
        res.status(500).json({ error: error.message });
    }
});

// READ - Get a specific user
exports.getUser = onRequest({cors: true}, async (req, res) => {
    if (!verifyAdmin(req, res)) return;

    try {
        const userId = req.query.userId || req.body.userId;

        if (!userId) {
            return res.status(400).json({ error: "Missing userId parameter" });
        }

        const snapshot = await db.ref(`users/${userId}`).once('value');
        const user = snapshot.val();

        if (!user) {
            return res.status(404).json({ error: `User with ID ${userId} not found` });
        }

        res.status(200).json({ userId, user });

    } catch (error) {
        console.error("Error fetching user:", error);
        res.status(500).json({ error: error.message });
    }
});

// UPDATE - Update an existing user
exports.updateUser = onRequest({cors: true}, async (req, res) => {
    if (!verifyAdmin(req, res)) return;

    try {
        const { userId, name, password, role, fingerprintId } = req.body;

        if (!userId) {
            return res.status(400).json({ error: "Missing userId" });
        }

        const userRef = db.ref(`users/${userId}`);
        const snapshot = await userRef.once('value');

        if (!snapshot.exists()) {
            return res.status(404).json({ error: `User with ID ${userId} not found` });
        }

        const updates = { updatedAt: new Date().toISOString() };

        if (name !== undefined) updates.name = name;
        if (password !== undefined) updates.password = password;
        if (role !== undefined) {
            if (role !== 'admin' && role !== 'student') {
                return res.status(400).json({
                    error: "Invalid role. Must be 'admin' or 'student'"
                });
            }
            updates.role = role;
        }
        if (fingerprintId !== undefined) updates.fingerprintId = fingerprintId;

        await userRef.update(updates);

        const updatedSnapshot = await userRef.once('value');
        const updatedUser = updatedSnapshot.val();

        res.status(200).json({
            message: "User updated successfully",
            userId,
            user: updatedUser
        });

    } catch (error) {
        console.error("Error updating user:", error);
        res.status(500).json({ error: error.message });
    }
});

// DELETE - Remove a user
exports.deleteUser = onRequest({cors: true}, async (req, res) => {
    if (!verifyAdmin(req, res)) return;

    try {
        const userId = req.query.userId || req.body.userId;

        if (!userId) {
            return res.status(400).json({ error: "Missing userId parameter" });
        }

        const userRef = db.ref(`users/${userId}`);
        const snapshot = await userRef.once('value');

        if (!snapshot.exists()) {
            return res.status(404).json({ error: `User with ID ${userId} not found` });
        }

        const user = snapshot.val();
        await userRef.remove();

        res.status(200).json({
            message: "User deleted successfully",
            userId,
            deletedUser: user
        });

    } catch (error) {
        console.error("Error deleting user:", error);
        res.status(500).json({ error: error.message });
    }
});

// ============================================
// SCHEDULE CRUD ENDPOINTS
// ============================================

// Validate schedule entry
const validateScheduleEntry = (entry, index) => {
    const errors = [];

    if (!entry.dayOfWeek || entry.dayOfWeek < 1 || entry.dayOfWeek > 7) {
        errors.push(`Entry ${index}: dayOfWeek must be between 1 (Monday) and 7 (Sunday)`);
    }

    if (entry.hour === undefined || entry.hour < 0 || entry.hour > 23) {
        errors.push(`Entry ${index}: hour must be between 0 and 23`);
    }

    if (entry.minute === undefined || entry.minute < 0 || entry.minute > 59) {
        errors.push(`Entry ${index}: minute must be between 0 and 59`);
    }

    if (!entry.duration || entry.duration < 1 || entry.duration > 480) {
        errors.push(`Entry ${index}: duration must be between 1 and 480 minutes`);
    }

    if (!entry.courseName || entry.courseName.length === 0) {
        errors.push(`Entry ${index}: courseName is required`);
    } else if (entry.courseName.length > 31) {
        errors.push(`Entry ${index}: courseName must be 31 characters or less`);
    }

    if (!entry.instructor || entry.instructor.length === 0) {
        errors.push(`Entry ${index}: instructor is required`);
    } else if (entry.instructor.length > 31) {
        errors.push(`Entry ${index}: instructor must be 31 characters or less`);
    }

    return errors;
};

// GET - Retrieve the schedule
exports.getSchedule = onRequest({cors: true}, async (req, res) => {
    try {
        const snapshot = await db.ref('schedule').once('value');
        const schedule = snapshot.val();

        if (!schedule) {
            return res.status(200).json({
                schedule: [],
                message: "No schedule found"
            });
        }

        res.status(200).json({ schedule });

    } catch (error) {
        console.error("Error fetching schedule:", error);
        res.status(500).json({ error: error.message });
    }
});

// PUT - Update/replace the entire schedule
exports.updateSchedule = onRequest({cors: true}, async (req, res) => {
    if (!verifyAdmin(req, res)) return;

    try {
        const { schedule } = req.body;

        if (!schedule) {
            return res.status(400).json({ error: "Missing schedule in request body" });
        }

        if (!Array.isArray(schedule)) {
            return res.status(400).json({ error: "Schedule must be an array" });
        }

        if (schedule.length > 50) {
            return res.status(400).json({ error: "Schedule cannot exceed 50 entries" });
        }

        // Validate all entries
        const allErrors = [];
        schedule.forEach((entry, index) => {
            const errors = validateScheduleEntry(entry, index + 1);
            allErrors.push(...errors);
        });

        if (allErrors.length > 0) {
            return res.status(400).json({
                error: "Validation failed",
                validationErrors: allErrors
            });
        }

        // Save to Firebase
        const scheduleRef = db.ref('schedule');
        await scheduleRef.set({
            entries: schedule,
            updatedAt: new Date().toISOString(),
            updatedBy: "admin"
        });

        res.status(200).json({
            message: "Schedule updated successfully",
            entryCount: schedule.length,
            schedule: {
                entries: schedule,
                updatedAt: new Date().toISOString()
            }
        });

    } catch (error) {
        console.error("Error updating schedule:", error);
        res.status(500).json({ error: error.message });
    }
});
