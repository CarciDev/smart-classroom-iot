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
